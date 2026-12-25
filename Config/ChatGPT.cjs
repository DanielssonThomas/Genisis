const fs = require("node:fs");
const path = require("node:path");
const os = require("node:os");
const {spawnSync,spawn} = require("node:child_process");

// Only the installed CLI handles account credentials. Never resume a thread.
const cli = path.join(process.env.APPDATA, "npm/node_modules/@openai/codex/bin/codex.js");
const home = process.env.CODEX_HOME || path.join(os.homedir(), ".codex");
function run(args, cwd, input) {
    return spawnSync(process.execPath, [cli, ...args], {
        cwd, windowsHide:true, encoding:"utf8", input, timeout:90000,
        maxBuffer:1024*1024, env:{...process.env, RUST_LOG:"off"}
    });
}
function models() {
    const status = run(["login","status"],os.tmpdir());
    if(status.status || !/Logged in using ChatGPT/i.test(status.stdout+status.stderr)) return [];
    return JSON.parse(fs.readFileSync(path.join(home,"models_cache.json"),"utf8")).models
        .filter(m=>m.visibility==="list" && /^[a-z0-9._-]+$/i.test(m.slug)).map(m=>m.slug);
}
function decide(request) {
    const model = request.model.slice("ChatGPT / ".length);
    if(!models().includes(model)) throw Error("Unavailable model");
    const dir = fs.mkdtempSync(path.join(os.tmpdir(),"genisis-"));
    try {
        const schema = request.format;
        delete schema.properties.offer;
        schema.required=Object.keys(schema.properties);
        for(const field of ["actor","decision"]){
            const item=schema.properties[field];
            item.enum=[item.const]; delete item.const;
        }
        const file=path.join(dir,"schema.json");
        fs.writeFileSync(file,JSON.stringify(schema));
        const instructions=path.join(dir,"role.txt");
        fs.writeFileSync(instructions,request.system);
        const disabled=["shell_tool","unified_exec","view_image","computer_use","apps","plugins",
            "image_generation","multi_agent","multi_agent_v2","hooks","memories","skill_search",
            "shell_snapshot","js_repl"];
        const args=["exec","--ephemeral","--ignore-user-config","--ignore-rules","--skip-git-repo-check",
            "--sandbox","read-only","--model",model,"--output-schema",file,"--json",
            "-c","approval_policy=never","-c","web_search=disabled","-c","project_doc_max_bytes=0",
            "-c","skills.include_instructions=false","-c","model_instructions_file="+JSON.stringify(instructions),
            ...disabled.flatMap(k=>["--disable",k]),"-"];
        const result=run(args,dir,request.prompt);
        if(result.status!==0) throw Error("Request failed");
        const events=result.stdout.trim().split(/\r?\n/).map(line=>JSON.parse(line));
        if(events.some(e=>e.item && !["agent_message","reasoning"].includes(e.item.type))) throw Error("Unexpected tool event");
        const answer=events.filter(e=>e.type==="item.completed" && e.item.type==="agent_message").pop();
        const usage=events.findLast(e=>e.type==="turn.completed")?.usage;
        return {response:answer.item.text,prompt_eval_count:usage?.input_tokens,
            eval_count:usage?.output_tokens,cost_usd:usage?.cost_usd};
    } finally { fs.rmSync(dir,{recursive:true,force:true}); }
}
if(process.argv[2]==="serve"){
    const pid=Number(process.argv[3]);
    if(!Number.isSafeInteger(pid) || pid<=0) process.exit(1);
    const server=spawn("ollama.exe",["serve"],{
        cwd:os.homedir(),windowsHide:true,stdio:"ignore",
        env:{...process.env,OLLAMA_HOST:"127.0.0.1:11434",OLLAMA_NO_CLOUD:"1"}
    });
    server.on("error",()=>process.exit(1));
    server.on("exit",()=>process.exit(0));
    setInterval(()=>{
        try { process.kill(pid,0); } catch { server.kill(); }
    },2000);

} else (async()=>{
    const tools=path.join(process.env.LOCALAPPDATA || os.homedir(),"hermes/tools");
    const dir=process.env.GENISIS_HERMES_MODELS || "D:/Hermes/models";
    let server=process.env.GENISIS_LLAMA_SERVER;
    if(!server && fs.existsSync(tools)){
        server=fs.readdirSync(tools).filter(name=>/^llamacpp-/i.test(name))
            .sort((a,b)=>b.localeCompare(a,"en",{numeric:true}))
            .map(name=>path.join(tools,name,"llama-server.exe")).find(file=>fs.existsSync(file));
    }
    const hermes=server && fs.existsSync(server) && fs.existsSync(dir)?fs.readdirSync(dir,{withFileTypes:true})
        .filter(entry=>entry.isFile() && /^[a-z0-9][a-z0-9 ._+-]{0,80}\.gguf$/i.test(entry.name)
            && !/(?:mmproj|projector|adapter|lora|embedding|reranker|tokenizer|vocab|vision|\d+-of-\d+)/i.test(entry.name))
        .map(entry=>"Hermes / "+entry.name.slice(0,-5)):[];
    if(process.argv[2]==="list"){
        let cloud=[];
        try {cloud=models();} catch {}
        return {models:cloud,hermes};
    }
    const request=JSON.parse(fs.readFileSync(process.argv[2],"utf8"));
    if(!request.model.startsWith("Hermes / ")) return decide(request);
    if(!hermes.includes(request.model)) throw Error("Unavailable GGUF");
    const port=require("node:crypto").randomInt(49152,65536);
    const secret=require("node:crypto").randomUUID();
    const file=path.join(dir,request.model.slice("Hermes / ".length)+".gguf");
    const child=spawn(server,["-m",file,"--host","127.0.0.1","--port",String(port),"--api-key",secret,
        "--offline","--ctx-size","8192","--reasoning","off"],{windowsHide:true,stdio:"ignore"});
    let failed=false;
    child.on("error",()=>{failed=true;});
    const origin="http://127.0.0.1:"+port;
    try {
        for(let i=0;i<180;i++){
            if(failed || child.exitCode!==null) throw Error("Model load failed");
            const ready=await fetch(origin+"/health",{redirect:"error",signal:AbortSignal.timeout(1000)}).catch(()=>null);
            if(ready?.ok){
                const result=await fetch(origin+"/v1/chat/completions",{
                    method:"POST",redirect:"error",signal:AbortSignal.timeout(90000),
                    headers:{"Content-Type":"application/json",Authorization:"Bearer "+secret},
                    body:JSON.stringify({messages:[{role:"system",content:request.system},{role:"user",content:request.prompt}],
                        temperature:request.options.temperature,max_tokens:request.options.num_predict,
                        response_format:{type:"json_schema",json_schema:{name:"decision",schema:request.format}}})
                });
                if(!result.ok) return {diagnostic:"Generation HTTP "+result.status};
                const answer=await result.json();
                if(answer.choices[0].finish_reason==="length") return {diagnostic:"Reply exceeded token budget"};
                return {response:answer.choices[0].message.content,prompt_eval_count:answer.usage.prompt_tokens,
                    eval_count:answer.usage.completion_tokens,eval_duration:answer.timings?.predicted_ms*1e6 || 0};
            }
            await new Promise(resolve=>setTimeout(resolve,250));
        }
        throw Error("Model load timed out");
    } catch(error) {
        const diagnostic=error.name==="TimeoutError"?"Generation timed out":
            failed || child.exitCode!==null?"llama-server exited during load or generation":
            error.message==="Model load timed out"?"Model load timed out":"Invalid or disconnected llama-server response";
        return {diagnostic};
    } finally {child.kill();}
})().then(result=>process.stdout.write(JSON.stringify(result))).catch(()=>{process.exitCode=1;});
