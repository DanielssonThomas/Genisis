// The last edited profile is independent of the four named presets.
// Retain the old keys in GameUserSettings.ini so existing users keep their choices.
namespace {
constexpr auto DisplaySection=TEXT("Genisis.Display");
constexpr auto CustomSection=TEXT("Genisis.Custom");
}

void AStormView::ReadDisplay(const TCHAR* section){
    auto read=[&](const TCHAR* option,int& value){
        bool found=GConfig->GetInt(section,option,value,GGameUserSettingsIni);
        value=FMath::Clamp(value,0,3);
        return found;
    };
    read(TEXT("RenderPreset"),RenderPreset);
    read(TEXT("Fidelity"),Fidelity);
    Graphics.Preset(Fidelity);
    CustomGraphics=false;
    GConfig->GetBool(section,TEXT("Custom"),CustomGraphics,GGameUserSettingsIni);
    Graphics.Each([&](const TCHAR* key,int& value,int fallback){
        if(!read(key,value)) value=fallback;
        CustomGraphics|=value!=Fidelity;
    });
    EnvironmentEffects=Meadow::Effects[Fidelity];
    GConfig->GetInt(section,TEXT("EnvironmentEffects"),EnvironmentEffects,GGameUserSettingsIni);
    EnvironmentEffects&=Meadow::AllEffects;
    CustomGraphics|=EnvironmentEffects!=Meadow::Effects[Fidelity];
}

void AStormView::WriteDisplay(const TCHAR* section){
    auto save=[&](const TCHAR* key,int value,int=0){GConfig->SetInt(section,key,value,GGameUserSettingsIni);};
    save(TEXT("Fidelity"),Fidelity);
    save(TEXT("RenderPreset"),RenderPreset);
    save(TEXT("EnvironmentEffects"),EnvironmentEffects);
    Graphics.Each(save);
    GConfig->SetBool(section,TEXT("Custom"),CustomGraphics,GGameUserSettingsIni);
}

void AStormView::Rendering(CampUI::Sheet& ui,float x,float y,float width,float foot){
    using namespace CampUI;
    using namespace Meadow;
    const int oldRange=RenderPreset;
    int profile=-1;
    bool edit=false;
    ui.heading(x,y+78,width,TEXT("QUALITY PRESET"));
    for(int j=0;j<=4;j++){
        bool selected=CustomGraphics?j==4:j==Fidelity;
        if(ui.button(x+j*width/5,y+90,width/5-6,34,j==4?TEXT("Custom"):Levels[j].Name,selected)) profile=j;
    }
    const float span=(width-32)/2,step=(foot-y-286)/4;
    auto row=[&](int side,int index,const TCHAR* label,int& option,const FString& hint,auto caption,int count=4){
        const float left=x+side*(span+32),center=y+196+step*index;
        ui.text(left,center-32,span,label,Paper,12,true);
        const float slot=span/count;
        for(int j=0;j<count;j++){
            if(ui.button(left+j*slot,center-15,slot-5,30,caption(j),j==FMath::Min(option,count-1))){
                option=j;
                edit=true;
            }
        }
        ui.text(left,center+30,span-4,hint,Muted,Body);
    };
    auto name=[](int j){return Levels[j].Name;};
    const int scale=Levels[Graphics.Resolution].Scale;
    row(0,0,TEXT("Resolution scale"),Graphics.Resolution,
        FString::Printf(TEXT("Renders at %d × %d in this window. The interface stays sharp."),Canvas->SizeX*scale/100,Canvas->SizeY*scale/100),
        [](int j){return FString::Printf(TEXT("%d%%    %s"),Levels[j].Scale,Levels[j].AA==2?TEXT("TAA"):TEXT("FXAA"));},3);
    row(0,1,TEXT("Texture quality"),Graphics.Textures,TEXT("Controls streamed detail and texture filtering on slopes."),name);
    row(0,2,TEXT("Geometry quality"),Graphics.Geometry,TEXT("Adjusts mesh detail on clothing, props and terrain."),name);
    row(0,3,TEXT("Animation quality"),Graphics.Animation,TEXT("Update budget for ordinary motion. Nearby action has priority."),
        [](int j){return FString::Printf(TEXT("%d Hz"),Levels[j].FPS);});
    row(1,0,TEXT("Foliage density"),Graphics.Foliage,TEXT("Decorative grass and crowns. Harvestable trees stay in place."),name);
    row(1,1,TEXT("View distance"),RenderPreset,TEXT("Secondary scenery only. Presets keep this distance."),
        [](int j){return DrawMetres[j]?FString::Printf(TEXT("%d m"),DrawMetres[j]):FString(TEXT("Unlimited"));});
    row(1,2,TEXT("Shadow quality"),Graphics.Shadow,TEXT("Adjusts shadow resolution and the number of cascades."),name);
    row(1,3,TEXT("Shadow distance"),Graphics.ShadowDistance,TEXT("The shadow range grows with the camera up to this limit."),
        [](int j){return FString::Printf(TEXT("%d m"),int(Levels[j].ShadowReach/100));});
    ui.heading(x,foot-117,width,TEXT("ENVIRONMENTAL EFFECTS"));
    const TCHAR* options[]={TEXT("Bounce light"),TEXT("Reflections"),TEXT("Undergrowth"),TEXT("Shadows"),TEXT("Volumetric fog")};
    for(int j=0;j<5;j++){
        const int flag=1<<j;
        const bool enabled=(EnvironmentEffects&flag)!=0;
        const FString label=FString(options[j])+(enabled?TEXT("    On"):TEXT("    Off"));
        if(ui.button(x+j*width/5,foot-99,width/5-6,34,label,enabled)){
            EnvironmentEffects^=flag;
            edit=true;
        }
    }
    ui.text(x,foot-33,width,TEXT("Choose Custom to return to your last mix. Settings are saved here on this computer."),Muted,11);
    if(profile<0 && !edit) return;
    if(profile>=0){
        if(CustomGraphics) WriteDisplay(CustomSection); // Include pre-Custom profiles.
        if(profile==4){
            int stored=0;
            if(GConfig->GetInt(CustomSection,TEXT("Fidelity"),stored,GGameUserSettingsIni)) ReadDisplay(CustomSection);
            CustomGraphics=true;
        }else{
            Fidelity=profile;
            Graphics.Preset(profile);
            EnvironmentEffects=Effects[profile];
            CustomGraphics=false;
        }
    }else CustomGraphics=true;
    ApplyFidelity();
    if(Grove && oldRange!=RenderPreset) Grove->SetRange(DrawMetres[RenderPreset]);
    WriteDisplay(DisplaySection);
    if(CustomGraphics) WriteDisplay(CustomSection);
    GConfig->Flush(false,GGameUserSettingsIni);
}
