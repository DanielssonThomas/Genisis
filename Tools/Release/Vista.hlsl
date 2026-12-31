// The camera ray intersects the ground plane even outside the mesh. Anchor the
// outer banks of mist in metres so they stay in place during orbit and return.
float3 scene = Frame.rgb;
float3 back = normalize(BackRay.xyz);
float2 ground = Eye.xy-back.xy*Eye.z/max(.08,back.z);
float2 metres = float2(ground.y,-ground.x)*.01;
float2 actual = float2(Position.y,-Position.x)*.01;
float amount = Season.r;
float day = Season.g;
float rain = Season.b;
float2 p = metres;
bool land = max(abs(actual.x),abs(actual.y)) < WorldMetres*.5+1 && abs(Position.z)<34000;
float3 result = scene;
if(land){
    // Relief data is sampled from the world's existing terrain. It contains
    // neither discovery flags nor the positions of buildings or supplies.
    float2 uv = saturate(actual/WorldMetres+.5);
    float4 field = Texture2DSampleLevel(Relief,ReliefSampler,uv,0);
    float2 dx = float2(6./WorldMetres,0);
    float2 dy = dx.yx;
    float east = Texture2DSampleLevel(Relief,ReliefSampler,saturate(uv+dx),0).r;
    float west = Texture2DSampleLevel(Relief,ReliefSampler,saturate(uv-dx),0).r;
    float north = Texture2DSampleLevel(Relief,ReliefSampler,saturate(uv-dy),0).r;
    float south = Texture2DSampleLevel(Relief,ReliefSampler,saturate(uv+dy),0).r;
    float2 slope = float2(east-west,south-north);
    float3 normal = normalize(float3(-slope*7.7,1));
    float light = dot(normal,float3(-.57,-.60,.56));
    float ridge = saturate(field.g*1.35);
    float canopy = field.b;
    float wet = saturate(field.a*1.4);
    float flow = smoothstep(.63,.98,field.a);
    float level = dot(scene,float3(.21,.72,.07));
    float3 pigment = lerp(level.xxx,scene,1.30);
    pigment = (pigment-.32)*1.31+.32;
    pigment += float3(.050,.018,-.015)*ridge+float3(-.025,.01,-.02)*canopy
              +float3(-.015,.024,.046)*wet;
    float relief = clamp((light-.53)*.39,-.32,.19);
    float3 lit = pigment*(.98+.24*field.r-.17*canopy-.07*wet+relief);
    lit += float3(.037,.034,.025)*ridge*max(0.,light);
    float3 water = float3(.115,.305,.355) + (.16*level).xxx;
    lit = lerp(lit,water,.62*flow);
    // Keep the world's time and rain response, including night-time firelight.
    result = lerp(scene,saturate(lit),(.58+.42*day)*(1.-rain*.18));
}

// The horizon is atmospheric dressing only. Nothing here is selectable.
struct MistShape {
    float wave(float2 x){
        float2 i=floor(x);
        float2 f=frac(x);
        f=f*f*(3-2*f);
        // Integer lattice offsets give adjoining cells identical corner values.
        float4 seed=dot(i,float2(123.,59.))+float4(0.,123.,59.,182.);
        float4 q=frac(sin(seed)*14537.27);
        float2 h=lerp(q.xz,q.yw,f.x);
        return lerp(h.x,h.y,f.y);
    }
};
MistShape mist;
float2 q = abs(p)-(WorldMetres*.5-160.);
float edge = length(max(q,0.))+min(max(q.x,q.y),0.)-122.;
if(!land || edge>-145.){
    float2 c = mul(float2x2(.86,.5,-.5,.86),p);
    float hills = mist.wave(c/273.);
    float2 curl = float2(mist.wave(c/154.),mist.wave(c.yx/103.+6.));
    float2 z = c + 106.*curl;
    float low = mist.wave(z/97.);
    float mid = mist.wave(z/39.);
    float fine = mist.wave(z/14.);
    float veil = .49*low+.30*mid+.14*fine+.07*curl.x;
    float shape = edge+78.*(veil-.5)+49.*(hills-.5);
    float fog = smoothstep(-78.,36.,shape);
    float outer = smoothstep(-12.,415.,shape);
    float swell = smoothstep(.28,.75,veil*.62+hills*.38);
    float3 shade = float3(.075,.150,.178);
    float3 blue = float3(.194,.311,.342);
    float3 cloud = float3(.52,.61,.613);
    float3 sky = lerp(shade,blue,.12+.88*hills);
    sky = lerp(sky,cloud,(.22+.61*swell+.17*mid)*(1.-outer*.72));
    sky += (fine-.5)*.032;
    sky *= lerp(float3(.45,.54,.69),float3(1.,1.,.98),day)*(1.-rain*.16);
    if(land){
        result=lerp(result,sky,min(.965,max(fog,smoothstep(0.,38.,edge))));
    }else{
        // Carry the colour of the distant discovery veil across its last texel.
        float grey=dot(sky,float3(.21,.72,.07));
        float3 haze=grey*float3(.49,.65,.76)+float3(.09,.13,.16);
        result=lerp(sky,haze,.36*(1.-smoothstep(100.,310.,edge)));
    }
}
return lerp(scene,saturate(result),amount);
