#pragma once
/* Current account only. The only writer is the explicit settings/tray click.
   The Run value itself is the source of truth, never a flag in settings.ini. */
#define CURRENT_ACCOUNT ((Handle)(I64)-2147483647LL)
#define LOGIN_KEY W("Software\\Microsoft\\Windows\\CurrentVersion\\Run")
#define LOGIN_VALUE W("SproutPaw")
#define LOGIN_SUFFIX L"\" --sproutpaw-startup"
enum { COMMAND_LIMIT=260, QUERY_VALUE=1, SET_VALUE=2, STRING_VALUE=1,
       MISSING_VALUE=2, MISSING_KEY=3 };
static int loginInvocation(Str cmd){
    /* We register precisely one quoted path followed by one argument. */
    if(!cmd||*cmd!='"')return 0;
    cmd++;
    if(!*cmd||*cmd=='"')return 0;
    while(*cmd&&*cmd!='"')cmd++;
    return equals(cmd,(Str)LOGIN_SUFFIX);
}
static U32 loginCommand(U16 *buf){
    const U32 suffix=(U32)(sizeof(LOGIN_SUFFIX)/sizeof(U16)-1);
    const U32 capacity=COMMAND_LIMIT-suffix;
    buf[0]='"';
    U32 n=GetModuleFileNameW(0,buf+1,capacity);
    if(!n||n>=capacity)return 0;
    buf[1+n]=0;append(buf,(Str)LOGIN_SUFFIX);
    return (2+n+suffix)*sizeof(U16);
}
static int loginState(Handle key){
    U16 data[COMMAND_LIMIT+1],expected[COMMAND_LIMIT+1];
    U32 bytes=sizeof(data),type=0;
    int code=RegQueryValueExW(key,LOGIN_VALUE,0,&type,(U8*)data,&bytes);
    if(code==MISSING_VALUE)return START_OFF;
    /* Never replace or remove a same-named value belonging to another app. */
    if(code||type!=STRING_VALUE||bytes<4||bytes>sizeof(data)||(bytes&1))return START_UNAVAILABLE;
    U32 n=bytes/2;
    if(data[n-1])return START_UNAVAILABLE;
    for(U32 i=0;i+1<n;i++)if(!data[i])return START_UNAVAILABLE;
    if(!loginInvocation(data))return START_UNAVAILABLE;
    return loginCommand(expected)&&!lstrcmpiW(data,expected)?START_ON:START_MOVED;
}
static int getStartup(void){
    Handle key=0;
    int code=RegOpenKeyExW(CURRENT_ACCOUNT,LOGIN_KEY,0,QUERY_VALUE,&key);
    if(code==MISSING_VALUE||code==MISSING_KEY)return START_OFF;
    if(code)return START_UNAVAILABLE;
    int result=loginState(key);
    RegCloseKey(key);
    return result;
}
static void refreshStartup(void){
    int state=getStartup();
    if(view.startup!=state){view.startup=state;repaint();}
}
static void toggleStartup(void){
    int old=view.startup;
    refreshStartup();
    if(old!=view.startup)return; /* external edit, present the new state first */
    if(old==START_UNAVAILABLE){
        MessageBoxW(panel,TR("无法读取芽团的启动项，或同名启动项已被占用。未作更改。",
          "The startup entry is unavailable or its name is in use. Nothing was changed."),TITLE,0x30);
        return;
    }
    int enable=old==START_OFF;
    U16 command[COMMAND_LIMIT+1];
    U32 bytes=enable?loginCommand(command):0;
    if(enable&&!bytes){
        MessageBoxW(panel,TR("无法取得完整的程序路径。请将芽团移至路径较短的文件夹后重试。",
          "Could not obtain a usable path. Move SproutPaw to a shorter path and try again."),TITLE,0x30);
        return;
    }
    Handle key=0;
    int code=RegOpenKeyExW(CURRENT_ACCOUNT,LOGIN_KEY,0,QUERY_VALUE|SET_VALUE,&key);
    if(enable&&(code==MISSING_VALUE||code==MISSING_KEY))
        code=RegCreateKeyExW(CURRENT_ACCOUNT,LOGIN_KEY,0,0,0,QUERY_VALUE|SET_VALUE,0,&key,0);
    if(!code){
        if(loginState(key)!=old)code=1;
        else if(enable)code=RegSetValueExW(key,LOGIN_VALUE,0,STRING_VALUE,(const U8*)command,bytes);
        else code=RegDeleteValueW(key,LOGIN_VALUE);
        RegCloseKey(key);
    }
    refreshStartup();
    if(code||view.startup!=(enable?START_ON:START_OFF)){
        MessageBoxW(panel,TR("无法更新登录自启动设置，请检查当前账户的启动应用权限后重试。",
          "Could not update startup. Check your account's startup permissions and try again."),TITLE,0x30);
    }
}
