// Offline tests for the CarryAll page in VISE Menu (src/settings_menu.h).
// A pretend VISE Menu holds the rows and presses them. Synthetic only: nothing
// here shows how the real menu looks or behaves in the game.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wreturn-type" // only a real main may omit return
#define main carryall_regression_main // reuse the mock helpers, skip that main
#include "test.cpp"
#undef main
#pragma GCC diagnostic pop

namespace sm=settings_menu;

#ifdef REAL_VISE_MENU // optional: link VISE's own registry instead, see docs/DEVELOPMENT.md
extern "C" const void* real_menu_table();
extern "C" bool real_menu_press(const char* label,int value);
extern "C" int real_menu_value(const char* label);
extern "C" bool real_menu_visible(const char* label);
extern "C" const char* real_menu_text(const char* label);
extern "C" int real_menu_rows();
extern "C" int real_menu_option(const char* label,const char* option);
extern "C" void real_menu_forget();
static const sm::Table* table(){return static_cast<const sm::Table*>(real_menu_table());}
static bool press(const char* l,int v){return real_menu_press(l,v);}
static int value(const char* l){return real_menu_value(l);}
static bool shown(const char* l){return real_menu_visible(l);}
static std::string text(const char* l){return real_menu_text(l);}
static int row_count(){return real_menu_rows();}
static int option(const char* l,const char* o){return real_menu_option(l,o);}
static void forget(){real_menu_forget();}
#else
struct Item{sm::Kind kind{};std::string label,text;int value=0,min=0,max=0;std::vector<std::string> options;sm::ValueFn fn=nullptr;void* user=nullptr;bool visible=true,info=false;sm::ActionFn action=nullptr;};
static std::map<uint64_t,Item> items;static uint64_t next_item=1,page_handle=0;static unsigned refuse_after=1000;
static int put(Item item,sm::Handle* out){
    if(!page_handle||items.size()>=refuse_after)return VISE_ERR_NOT_SUPPORTED;
    for(const auto& [h,i]:items)assert(i.label!=item.label); // the label is also the row's name
    assert(!item.label.empty()&&item.label.size()<=80);
    *out=++next_item;items[*out]=std::move(item);return VISE_OK;
}
static Item* find(uint64_t h){auto it=items.find(h);return it==items.end()?nullptr:&it->second;}
static int set_value(uint64_t h,int v){auto* i=find(h);if(!i)return VISE_ERR_INVALID_ARG;i->value=v;return VISE_OK;}
static int help_ok(const char* help){assert(std::strlen(help)>0&&std::strlen(help)<=240);return 1;}
static sm::Table fake{sizeof(sm::Table),1,2,
    [](const char* id,const char*,const char*,sm::Handle* out)->int{assert(std::string(id)=="carryall");items.clear();page_handle=*out=++next_item;return VISE_OK;},
    [](sm::Handle h)->int{if(h!=page_handle)return VISE_ERR_INVALID_ARG;page_handle=0;items.clear();return VISE_OK;},
    [](const char*,const char* l,const char* d,sm::ActionFn f,void* u,sm::Handle* o)->int{help_ok(d);Item i{};i.kind=sm::Kind::Reset;i.label=l;i.action=f;i.user=u;return put(i,o);},
    [](const char*,const char* l,const char* d,int32_t on,sm::ValueFn f,void* u,sm::Handle* o)->int{help_ok(d);return put({sm::Kind::Toggle,l,"",on,0,1,{},f,u},o);},
    nullptr,set_value,nullptr,
    [](const char*,const char* l,const char* d,int32_t v,int32_t a,int32_t b,int32_t s,sm::ValueFn f,void* u,sm::Handle* o)->int{help_ok(d);assert(s>0&&a<=v&&v<=b);return put({sm::Kind::Number,l,"",v,a,b,{},f,u},o);},
    nullptr,
    [](const char*,const char* l,const char* d,const char* const* p,uint32_t n,int32_t v,sm::ValueFn f,void* u,sm::Handle* o)->int{
        help_ok(d);assert(n>0&&n<=64&&v>=0&&static_cast<uint32_t>(v)<n);return put({sm::Kind::List,l,"",v,0,static_cast<int>(n)-1,{p,p+n},f,u},o);},
    [](const char*,const char* l,sm::Handle* o)->int{return put({sm::Kind::Header,l,"",0,0,0,{}},o);},
    set_value,nullptr,set_value,
    [](const char*,const char* l,const char* t,sm::Handle* o)->int{Item i{sm::Kind::Header,l,t,0,0,0,{}};i.info=true;return put(i,o);},
    [](sm::Handle h,const char* t)->int{auto* i=find(h);if(!i||!i->info)return VISE_ERR_INVALID_ARG;assert(std::strlen(t)<=120);i->text=t;return VISE_OK;},
    [](sm::Handle h,const char* l)->int{auto* i=find(h);if(!i)return VISE_ERR_INVALID_ARG;assert(std::strlen(l)<=80);i->label=l;return VISE_OK;},
    nullptr,
    [](sm::Handle h,int32_t v)->int{auto* i=find(h);if(!i)return VISE_ERR_INVALID_ARG;i->visible=v!=0;return VISE_OK;}};
static const sm::Table* table(){return &fake;}
static Item& row(const std::string& label){for(auto& [h,i]:items)if(i.label==label)return i;std::cerr<<"no row "<<label<<"\n";std::abort();}
static bool press(const char* l,int v){auto& i=row(l);assert(i.visible&&v>=i.min&&v<=i.max);i.value=v;i.fn(i.user,v);return true;}
static int value(const char* l){return row(l).value;}
static bool shown(const char* l){return row(l).visible;}
static std::string text(const char* l){return row(l).text;}
static int row_count(){return static_cast<int>(items.size());}
static int option(const char* l,const char* o){const auto& v=row(l).options;for(size_t i=0;i<v.size();++i)if(v[i]==o)return static_cast<int>(i);return -1;}
static void forget(){items.clear();page_handle=0;}
static void click(const char* l){auto& i=row(l);assert(i.visible&&i.action);i.action(i.user);}
#endif

static bool menu_open=false;
static int host_menu_open(void*,int32_t* out){*out=menu_open?1:0;return VISE_OK;}
static Clock::time_point t0=Clock::now();
static void step(int ms){t0+=std::chrono::milliseconds(ms);sm::tick(menu_open,t0);}
static void choose(const char* l,const char* o){const int i=option(l,o);assert(i>=0);assert(press(l,i));step(1);}
static std::string ini(){return read_text(config_path());}
static void write_ini(const std::string& s){std::ofstream(config_path(),std::ios::binary|std::ios::trunc)<<s;}
static bool has(const std::string& s,const char* part){return s.find(part)!=std::string::npos;}
static void start(vise_host_api_v1& host){vise_plugin_info_v1 info{};assert(vise_plugin_init(&host,&info)==VISE_OK);}

int main(){
    // ---- Editing INI text ----
    std::string s="\xEF\xBB\xBF[Gameplay]\r\n; RetrieveMode=7\r\nretrievemode = 0  ; my note\r\n\r\n[Keyboard]\r\nHoldMs=1\r\nHoldMs=2";
    assert(sm::replace_value(s,"Gameplay","RetrieveMode","1"));
    assert(s=="\xEF\xBB\xBF[Gameplay]\r\n; RetrieveMode=7\r\nretrievemode = 1  ; my note\r\n\r\n[Keyboard]\r\nHoldMs=1\r\nHoldMs=2");
    assert(sm::replace_value(s,"Keyboard","HoldMs","1500")&&has(s,"HoldMs=1500\r\nHoldMs=1500"));
    assert(!sm::replace_value(s,"Gameplay","HoldMs","9")&&!sm::replace_value(s,"Controller","HoldMs","9"));
    assert(sm::add_to_section(s,"Gameplay","EmptyDuffel=Off","\r\n")&&has(s,"; my note\r\nEmptyDuffel=Off\r\n\r\n[Keyboard]"));
    assert(sm::add_to_section(s,"Keyboard","Button=F9","\r\n")&&s.ends_with("HoldMs=1500\r\nButton=F9"));
    assert(!sm::add_to_section(s,"Controller","A=1","\r\n"));
    {std::string empty="[Gameplay]\nRetrieveMode=\n";assert(sm::replace_value(empty,"Gameplay","RetrieveMode","1")&&empty=="[Gameplay]\nRetrieveMode=1\n");}

    // ---- Without VISE Menu, and with one that is too old ----
    vise_host_api_v1 host{};host.size=sizeof(host);host.abi_major=1;host.abi_minor=2;
    host.log=logger;host.register_tick=reg;host.unregister_tick=unreg;host.invoke_native=invoke_native;host.resolve_native_name=resolve;
    host.is_menu_open=host_menu_open;
    start(host);const std::string original=ini();
    step(0);step(5000);assert(!sm::state.table&&!sm::state.stopped);
    static const sm::Table old=[]{sm::Table t=*table();t.size=offsetof(sm::Table,register_int);return t;}();
    static const sm::Table* current=&old;
    const sm::GetTable getter=[]()->const sm::Table*{return current;};
    std::memcpy(&mock_menu_export,&getter,sizeof(getter));mock_menu_module=&host;
    step(1000);assert(!sm::state.table&&sm::state.stopped);
    vise_plugin_shutdown(&host);assert(ini()==original); // nothing changed, nothing written

    // ---- The page shows the values in use ----
    current=table();start(host);t0=Clock::now();step(0);
    assert(sm::state.table);
    for(const auto& r:sm::state.rows)if(r.read){Settings copy=settings;assert(apply_value(copy,upper(r.section),upper(r.key),r.read(settings))&&r.read(copy)==r.read(settings));}
    const int rows=row_count();assert(rows==static_cast<int>(sm::state.rows.size())+1);
    assert(value("Key")==option("Key","Right mouse")&&value("Second key")==option("Second key","2")&&value("Button")==option("Button","LT")&&value("Second button")==option("Second button","D-pad Down"));
    assert(value("Check hidden gun every (ms)")==250&&value("Sling without a bag")==1);
    assert(shown("Second key")&&!shown("Key hold time (ms)")&&!shown("Key double tap time (ms)")&&shown("Second button")&&!shown("Button hold time (ms)"));
    // Every setting of the INI outside [Diagnostics] is on the page.
    {
        std::istringstream lines(DEFAULT_INI);std::string line,section;size_t count=0;
        while(std::getline(lines,line)){
            if(line.starts_with("["))section=line.substr(1,line.size()-2);
            const auto eq=line.find('=');if(line.empty()||line[0]==';'||eq==std::string::npos||section=="Diagnostics")continue;
            ++count;assert(std::any_of(sm::state.rows.begin(),sm::state.rows.end(),[&](const sm::Row& r){return r.section==section&&r.key==line.substr(0,eq);}));
        }
        assert(count==static_cast<size_t>(std::count_if(sm::state.rows.begin(),sm::state.rows.end(),[](const sm::Row& r){return r.read!=nullptr;})));
    }

    // ---- A change works at once and is saved a second later, with all comments kept ----
    press("Sling without a bag",0);step(1);assert(!settings.sling_without_bag&&ini()==original);
    choose("Empty duffel in your trunk","With the button");assert(settings.empty_duffel==EmptyDuffel::Button);
    assert(shown("Empty duffel design")&&!shown("Specific duffel"));
    choose("Empty duffel design","Random (Less Pink)");assert(settings.duffel_choice==DuffelChoice::LessPink&&!shown("Specific duffel"));
    choose("Empty duffel design","Specific");assert(settings.duffel_choice==DuffelChoice::Specific&&shown("Specific duffel")&&value("Specific duffel")==option("Specific duffel","Black"));
    choose("Specific duffel","Light gray");assert(settings.specific_duffel==0x7B719277u);
    choose("Empty duffel in your trunk","Off");assert(!shown("Empty duffel design")&&!shown("Specific duffel"));
    choose("Empty duffel in your trunk","With the button");assert(shown("Empty duffel design")&&shown("Specific duffel"));
    press("Wait for animations (ms)",6500);step(1);assert(settings.holster_timeout_ms==6500);
    step(1000);
    {
        std::string expected=original;
        const auto swap=[&](const std::string& a,const std::string& b){const auto at=expected.find(a);assert(at!=std::string::npos);expected.replace(at,a.size(),b);};
        swap("\nSlingWithoutBag=1","\nSlingWithoutBag=0");swap("\nEmptyDuffel=Always","\nEmptyDuffel=Button");swap("\nDuffelDesign=Random","\nDuffelDesign=Specific");swap("\nSpecificDuffel=Black","\nSpecificDuffel=LightGray");swap("\nHolsterTimeoutMs=4000","\nHolsterTimeoutMs=6500");
        assert(ini()==expected);
    }
    assert(!fs::exists("CarryAll.ini.tmp"));
    // An edit of the file while the game runs is not lost.
    {auto edited=ini();edited="; hello\n"+edited;write_ini(edited);press("Sling without a bag",1);step(1);step(1000);
     assert(ini().starts_with("; hello\n")&&has(ini(),"\nSlingWithoutBag=1")&&has(ini(),"\nEmptyDuffel=Button"));}

    // ---- Rows appear when they matter ----
    choose("Key press type","Hold");assert(settings.keyboard.timing.mode==1&&shown("Key hold time (ms)")&&!shown("Second key"));
    choose("Key press type","Double tap");assert(shown("Key double tap time (ms)")&&!shown("Key hold time (ms)"));
    press("Use the keyboard",0);step(1);assert(!shown("Key")&&!shown("Key press type")&&!shown("Key double tap time (ms)"));
    press("Use the keyboard",1);step(1);assert(shown("Key")&&shown("Key double tap time (ms)"));

    // ---- Choices that do not fit are never used ----
    menu_open=true;
    choose("Key press type","Double tap");choose("Key","Shift");assert(settings.keyboard.primary.key==VK_SHIFT);
    settings.keyboard.secondary=settings.keyboard.primary;
    choose("Key press type","Two buttons together");                    // Shift + Shift
    assert(settings.keyboard.timing.mode==2&&shown("Second key")&&has(text("Settings"),"two different keys"));
    step(3000);assert(value("Key press type")==option("Key press type","Two buttons together")); // the row does not jump back
    choose("Second key","G");                                            // now both choices fit
    assert(settings.keyboard.timing.mode==0&&settings.keyboard.secondary.key=='G'&&text("Settings")=="Changes are saved for you");
    choose("Second button","LT");assert(settings.controller.secondary==XINPUT_GAMEPAD_DPAD_DOWN&&has(text("Settings"),"two different buttons"));
    step(1000);assert(has(ini(),"SecondButton=DPadDown"));
    menu_open=false;step(1);                                             // closed: back to the real value
    assert(value("Second button")==option("Second button","D-pad Down")&&text("Settings")=="Changes are saved for you");
    // Live test 2026-12-29: scrolling to LT passes RB, which fits. Closing on LT must bring
    // back the button from before the scrolling, not RB.
    menu_open=true;step(1);
    for(const char* passed:{"D-pad Up","Menu (Start)","View (Back)","R3","L3","RT"})choose("Second button",passed);
    step(1500);choose("Second button","RB");choose("Second button","LT");
    assert(has(text("Settings"),"two different buttons")&&settings.controller.secondary==XINPUT_GAMEPAD_RIGHT_SHOULDER);
    menu_open=false;step(1);
    assert(settings.controller.secondary==XINPUT_GAMEPAD_DPAD_DOWN&&value("Second button")==option("Second button","D-pad Down"));
    step(1000);assert(has(ini(),"SecondButton=DPadDown"));
    // A choice that fits stays, also when the menu opens again and the next one does not fit.
    menu_open=true;step(1);choose("Second button","RB");menu_open=false;step(1);step(1000);
    menu_open=true;step(1);choose("Second button","LT");menu_open=false;step(1);step(1000);
    assert(settings.controller.secondary==XINPUT_GAMEPAD_RIGHT_SHOULDER&&has(ini(),"SecondButton=RB"));
    menu_open=true;step(1);choose("Second button","D-pad Down");menu_open=false;step(1);step(1000);
    // If the old button no longer fits either, the last one that did stays.
    menu_open=true;step(1);choose("Second button","RB");choose("Button","D-pad Down");choose("Second button","D-pad Down");
    menu_open=false;step(1);step(1000);
    assert(settings.controller.primary==XINPUT_GAMEPAD_DPAD_DOWN&&settings.controller.secondary==XINPUT_GAMEPAD_RIGHT_SHOULDER);
    menu_open=true;step(1);choose("Button","LT");choose("Second button","D-pad Down");menu_open=false;step(1);step(1000);
    {const auto keep=settings;settings.keyboard=KeyboardBinding{};settings.keyboard.primary={'P',true,true,false,"Ctrl+Shift+P"};
     assert(shortcuts_clash(settings));settings=keep;}

    // ---- Moving through the menu never stows or draws ----
    choose("Key press type","Single press");choose("Key","Right");
    xinput_get_state=get_pad;pad_connected=true;
    menu_open=true;on_tick(nullptr,0);on_tick(nullptr,0);
    mock_keys[VK_RIGHT]=true;mock_pad.Gamepad.bLeftTrigger=100;mock_pad.Gamepad.wButtons=XINPUT_GAMEPAD_DPAD_DOWN;
    const auto before=read_text(local_log_path);
    const auto toggled=[&]{const auto log=read_text(local_log_path).substr(before.size());return has(log,"Keyboard toggle")||has(log,"Controller toggle");};
    for(int i=0;i<5;++i)on_tick(nullptr,0);
    menu_open=false;for(int i=0;i<5;++i)on_tick(nullptr,0);              // still held after closing
    assert(!toggled());
    mock_keys[VK_RIGHT]=false;mock_pad={};on_tick(nullptr,0);
    mock_keys[VK_RIGHT]=true;on_tick(nullptr,0);assert(toggled());       // a new press works
    mock_keys[VK_RIGHT]=false;on_tick(nullptr,0);quick={};draw_check={};

    // ---- Controller off and on, and a file that cannot be written ----
    press("Use the controller",0);t0=Clock::now()+std::chrono::hours(1);step(0);assert(!settings.controller.timing.enabled&&!xinput_get_state&&!shown("Button"));
    press("Use the controller",1);step(1);assert(settings.controller.timing.enabled&&shown("Button"));
    step(1000);assert(sm::state.unsaved.empty());
    fs::create_directory("CarryAll.ini.tmp"); // the new file cannot be created
    const auto untouched=ini();press("Draw with empty hands",0);step(1);step(1000);
    assert(!settings.dynamic_drawing&&ini()==untouched&&has(text("Settings"),"Could not save")&&!sm::state.unsaved.empty());
    fs::remove("CarryAll.ini.tmp");press("Animate hiding",0);step(1);step(1000);
    assert(has(ini(),"\nDynamicDrawing=0")&&has(ini(),"\nStowAnimation=0"));

#ifndef REAL_VISE_MENU
    // ---- Reset to default: two presses, everything on the page, nothing else ----
    {
        const auto keep_ini=ini();const auto keep=settings;const char* again="Press again to reset everything";
        menu_open=true;step(1);
        click("Reset to default");step(1);assert(!settings.dynamic_drawing);              // one press only asks
        step(6000);click("Reset to default");step(1);assert(!settings.dynamic_drawing);   // too late: asks again
        press("Animate drawing",0);step(1);click("Reset to default");step(1);assert(!settings.dynamic_drawing); // another row in between
        menu_open=false;step(1);menu_open=true;step(1);click("Reset to default");step(1);assert(!settings.dynamic_drawing); // closed in between
        choose("Second button","LT");                                                     // a choice that does not fit
        click("Reset to default");step(1);click(again);step(1);
        const Settings defaults;
        const auto all_default=[&]{for(const auto& r:sm::state.rows)if(r.read)assert(r.read(settings)==r.read(defaults));};
        all_default();assert(sm::state.refused.empty()&&text("Settings")=="Everything is back to default");
        assert(value("Key")==option("Key","Right mouse")&&value("Second key")==option("Second key","2")&&value("Second button")==option("Second button","D-pad Down")&&value("Draw with empty hands")==1);
        step(1000);menu_open=false;step(1);step(1000);all_default();
        const auto fresh=settings;settings=Settings{};std::istringstream saved(ini());read_settings(saved);all_default();settings=fresh;
        // A diagnostic shortcut on 2: that shortcut and the keyboard stay, the rest is reset.
        choose("Key","G");press("Sling without a bag",0);step(1);assert(parse_hotkey("2",settings.snapshot,true));
        click("Reset to default");step(1);click(again);step(1);
        assert(settings.keyboard.primary.key=='G'&&settings.snapshot.key=='2'&&settings.sling_without_bag&&has(text("Settings"),"not the keyboard"));
        step(1000);write_ini(keep_ini);settings=keep;sm::show_real_values();
    }
#endif

    // ---- Spanish and French ----
    {
        menu_open=true;step(1);choose("Language / Idioma / Langue","Español");
        assert(settings.language==Language::Spanish&&shown("Key")&&text("Settings")==tr("Close this menu once to change its language"));
        step(1000);assert(has(ini(),"\nLanguage=Spanish")&&shown("Key"));     // the page stays while the menu is open
        menu_open=false;step(1);step(1);
        assert(row_count()==rows&&value("Language / Idioma / Langue")==2&&option("Botón","Cruceta abajo")>0&&text("Ajustes")=="Los cambios se guardan automáticamente");
        // Every text of the page is translated within VISE Menu's limits, except names that are the same.
        const auto check=[](const char* english,size_t limit){for(auto l:{Language::Spanish,Language::French}){const char* t=tr(english,l);assert(t!=english&&*t&&std::strlen(t)<=limit);}};
        const std::vector<std::string> same{"Ctrl","Shift","Alt","Insert","Xbox","PlayStation","English","Español","Français","Menu (Start)"};
        for(const auto& r:sm::rows()){
            if(std::string(r.label)!="Language / Idioma / Langue")check(r.label,80);
            if(*r.help)check(r.help,240);
            for(const auto& o:r.options)if(o.label.size()>3&&!std::count(same.begin(),same.end(),o.label))check(o.label.c_str(),80);
        }
        for(const Phrase& a:PHRASES)for(const Phrase& b:PHRASES)assert(&a==&b||std::strcmp(a.english,b.english)!=0);
        for(const char* english:{"Changes are saved for you","Close this menu once to change its language","Everything is back to default",
            "Reset, but not the keyboard: another CarryAll shortcut uses the default key","Could not save CarryAll.ini. Changes last until you close the game"})check(english,120);
        for(const char* why:{"this value is not possible","choose two different keys","choose two different buttons","another CarryAll shortcut uses this key","check the buttons"}){
            check(why,120);for(auto l:{Language::Spanish,Language::French})assert(std::strlen(tr("Not used yet: ",l))+std::strlen(tr(why,l))<=120);}
#ifndef REAL_VISE_MENU
        const auto keep_ini=ini();const auto keep=settings;                   // a reset keeps the language
        menu_open=true;step(1);click("Restablecer los valores predeterminados");step(1);click("Pulsa de nuevo para restablecer todos los ajustes");step(1);
        assert(settings.language==Language::Spanish&&text("Ajustes")=="Todos los ajustes vuelven a sus valores predeterminados");
        step(1000);menu_open=false;step(1);write_ini(keep_ini);settings=keep;sm::show_real_values();
#endif
        menu_open=true;step(1);choose("Language / Idioma / Langue","Français");menu_open=false;step(1);step(1000);
        assert(row_count()==rows&&has(ini(),"\nLanguage=French")&&option("Bouton","Croix bas")>0&&text("Réglages")=="Les changements sont enregistrés automatiquement");
        menu_open=true;step(1);choose("Language / Idioma / Langue","English");menu_open=false;step(1);step(1000);
        assert(row_count()==rows&&shown("Key")&&has(ini(),"\nLanguage=English"));
        // Automatic: the page follows the game, once the menu is closed. A chosen language does not.
        game_says=4;step(1000);step(1000);assert(shown("Key"));
        menu_open=true;step(1);choose("Language / Idioma / Langue","Automatic");step(1000);assert(shown("Key"));
        menu_open=false;step(1);step(1000);assert(has(ini(),"\nLanguage=Auto")&&shown("Tecla")&&value("Language / Idioma / Langue")==0);
        game_says=1;step(1000);step(1000);assert(shown("Touche"));
        menu_open=true;step(1);game_says=2;step(1000);step(1000);assert(shown("Touche")); // the player may be on the page
        menu_open=false;step(1);step(1000);assert(shown("Key"));                          // German: English
        game_says=0;step(1000);step(1000);assert(row_count()==rows&&shown("Key"));
        Settings other;assert(other.language==Language::Auto&&!apply_value(other,"GAMEPLAY","LANGUAGE","Klingon")&&other.language==Language::Auto);
    }

    // ---- VISE Menu forgets the page, is unloaded, or comes back ----
    forget();step(1000);assert(row_count()==rows&&value("Draw with empty hands")==0);
    mock_menu_module=nullptr;step(1000);assert(!sm::state.table);
    forget();mock_menu_module=&menu_open;step(1000);assert(sm::state.table&&row_count()==rows);
    // A change just before the game closes is still saved, and the page is removed.
    press("Animate hiding",1);vise_plugin_shutdown(&host);
    assert(has(ini(),"\nStowAnimation=1")&&row_count()==0);

    // ---- Old and unusual INIs ----
    // F13 or a chord is not in the list: it gets its own option and is not changed.
    write_ini("[Keyboard]\r\nButton=Ctrl+Shift+O\r\n");start(host);step(1000);
    assert(value("Key")==0&&option("Key","Ctrl+Shift+O (from the INI)")==0&&option("Key","Right")==63);
    vise_plugin_shutdown(&host);assert(ini()=="[Keyboard]\r\nButton=Ctrl+Shift+O\r\n");
    // A legacy INI keeps its old button when the first [Keyboard] value is saved.
    write_ini("[Keybinds]\nStow=Alt+F8\n");start(host);step(1000);
    choose("Key press type","Hold");press("Sling without a bag",0);step(1);step(1000);vise_plugin_shutdown(&host);
    assert(ini().starts_with("[Keybinds]\nStow=Alt+F8\n\n[Gameplay]\n")&&!has(ini(),"\r"));
    start(host);assert(settings.keyboard.primary.key==VK_F1+7&&settings.keyboard.primary.alt&&settings.keyboard.timing.mode==1&&!settings.sling_without_bag);
    // An INI deleted while the game runs comes back with the new value.
    step(1000);fs::remove(config_path());press("Draw with empty hands",0);step(1);step(1000);
    assert(has(ini(),"\r\nDynamicDrawing=0\r\n")&&has(ini(),"[Diagnostics]"));
    vise_plugin_shutdown(&host);
    // A host without is_menu_open (ABI 1.1) counts as closed, and the buttons work as before.
    host.abi_minor=1;menu_open=true;start(host);assert(!sm::is_open());menu_open=false;
#ifndef REAL_VISE_MENU
    // A page that VISE Menu refuses halfway is removed again, once.
    refuse_after=10;step(1000);assert(sm::state.stopped&&!sm::state.table&&items.empty());step(5000);assert(items.empty());
#endif
    vise_plugin_shutdown(&host);
    std::cout<<"PASS settings menu test\n";
}
