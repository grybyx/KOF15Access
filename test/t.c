int printf(const char*, ...);
#define main main_unused
#include "../src/ue.h"
#undef main
// Stubs
Settings S; int g_de=1; int g_gameLcid=0x407; volatile int g_menuOpen; DWORD g_gameThread; HWND g_gameWnd;
void prot_write(const char* f, const char* x, ...){ }
void logf(const char* f, ...){ }
void say(const char* t,int fl){ printf("SAY[%d]: %s\n",fl,t); }
void sayf(int fl,const char* f,...){}
int battle_active(void){return 0;}
int ue_num_objects(void){return 0;} void* ue_object_at(int i){return 0;} int ue_valid(void* o){return 0;}
int ue_fname_str(u32 idx,u32 num,char* out,int cap){ str_cpy(out,cap,(const char*)(u64)idx); return 0;}
const char* ue_name(void* o,char* b,int c){b[0]=0;return b;} const char* ue_class_name(void* o,char* b,int c){b[0]=0;return b;}
u32 ue_fname_lookup(const char* s){return 0;} void ue_path(void* o,char* out,int cap){out[0]=0;}
void* ue_find_class(const char* n){return 0;} int ue_class_isa(void* c,void* b){return 0;} int ue_off(void* c,const char* n){return -1;}
void* ue_func(void* c,const char* n){return 0;} void* ue_prop(void* s,const char* n){return 0;}
const char* ue_prop_type(void* p,char* b,int c){b[0]=0;return b;} int ue_call(void* o,void* f,void* p){return 0;}
int ue_text(void* t,char* o,int c){o[0]=0;return 0;} int ue_fstr(void* f,char* o,int c){o[0]=0;return 0;}
const char* ue_enum_name(void* e,i64 v,char* b,int c){b[0]=0;return b;} void* ue_prop_enum(void* p){return 0;} int ue_prop_bool(void* p,void* b){return 0;}
int ui_char_name(int id,char* o,int c){o[0]=0;return 0;}
int ue_isa(void* o,void* c){return 0;} void battle_signal(int w){} int battle_fighting(void){return 0;} void battle_learn_name(int i,const char* n){} unsigned long long probe_read64(const void* p,int* ok){*ok=1;return *(unsigned long long*)p;} void* ue_cdo(void* c){return 0;}
#include "../src/ui.c"
int main(){
  char o[512]; S.cmdlist=1;
  const char* tests[]={"<img id=\"HADOU_CMD\"/>+<img id=\"LP\"/>","<img id=\"ECommandIconID_SHOURYU_CMD\"/> <img id=\"HP\"/> oder <img id=\"HK\"/>",
    "<Default>Druecke</> <img id=\"Decision\"/> zum Bestaetigen","Kyo Kusanagi\r\n  Team","<img id=\"63\"/><img id=\"20\"/>","Ein\xEE\x80\x92 Symbol","<img id=\"R_YOGA_CMD\"/><img id=\"EX\"/>","<img id=\"2_CMD_HOLD\"/><img id=\"8_CMD\"/><img id=\"LK\"/>","<img id=\"Orange.XboxB\"/><img id=\"SpaceA\"/>Zurück","<img id=\"SpaceB\"/><img id=\"Orange.XboxRT\"/>+<img id=\"LeftRight\"/><img id=\"SpaceA\"/>Um 10 anpassen","<img id=\"Orange.KeySemicolon\"/> Melden","Drücke die <img id=\"Orange.XboxMenu\"/> -Taste","@MenuItem","Text Block"};
  for(unsigned i=0;i<sizeof tests/sizeof tests[0];i++){ speakable(tests[i],o,sizeof o); printf("[%s] -> [%s]\n",tests[i],o); }
  S.btnnames=1; speakable("<img id=\"HADOU_CMD\"/>+<img id=\"LP\"/>",o,sizeof o); printf("ABCD: %s\n",o);
  // fmt
  fmt(o,sizeof o,"%d|%5d|%05d|%x|%s|%-6s|%f|%.1f|%llu|%c|%%",-42,7,33,255,"abc","de",3.14159,2.25,(u64)1234567890123ULL,'Z'); printf("%s\n",o);
  fmt_dec(o,sizeof o,2.54f,1); printf("dec %s\n",o); fmt_dec(o,sizeof o,12.6f,1); printf("dec %s\n",o);
  wchar w[64]; u8_to_w("Grüße Ω 😀",w,64); char b[64]; w_to_u8(w,-1,b,64); printf("utf %s\n",b);
  char c[]="  a \r\n b\t c  "; str_clean(c); printf("clean [%s]\n",c);
  printf("num %d %d %d\n",str_is_number("12:30"),str_is_number("x"),str_is_number("Runde 1"));
  // classify
  static u8 fn[0x100]; 
  const char* names[]={"UpdateSwitcherIndex","OnFocusLost","ReceiveTick","MoveCursor","UpdateUnaryCursor","ItemStateSelect","ItemStateUnSele","SetTelopText","GetCursorIndex","OnKeyPressed","SetCppDebugMenuFocus","AnimNormal","AnimSelect","WindowUnselState"};
  for(unsigned i=0;i<sizeof names/sizeof names[0];i++) printf("%-24s -> %d\n",names[i],classify_name(names[i],fn));
  const char* n2[]={"TravelToScene_Order","OnPlayerOperationStart","OnRoundEnd","ConfirmAnimation_SelectOrder","ConfirmAnimation_Button","CancelAnimation_SelectOrder","SequenceEvent__ENTRYPOINTWBP_92_02_OrderSelect_Layout","Section_MemberSelect_Next","OnFocused"};
  for(unsigned i=0;i<sizeof n2/sizeof n2[0];i++) printf("%-40s -> %d\n",n2[i],classify_name(n2[i],fn));
  const char* tx[]={"T_UI_Btn_XSX_A","T_UI_Btn_XSX_LB","UI_Btn_PS4_Cross","T_ui_icon_xbox_y_01","T_UI_Key_U","btn_base"};
  for(unsigned i=0;i<sizeof tx/sizeof tx[0];i++){ glyph_word(tx[i],o,sizeof o); printf("%s -> [%s]\n",tx[i],o); }
  const char* ev[]={"EFocusType::NoFocus","HardFocus","ESel::UNSEL","SELECT","Normal","NONE","Inactive","ACTIVE","CURSOR_OFF","Deselect"};
  for(unsigned i=0;i<sizeof ev/sizeof ev[0];i++) printf("%s -> neg %d\n",ev[i],enum_negative(ev[i]));
  printf("SetWidthOverride -> %d\n", classify_name("SetWidthOverride",fn)); printf("OnHovered -> %d\n", classify_name("OnHovered",fn));
  return 0;
}
