#include "ui.h"
#include "imgui.h"
#include "icons_data.h"
#include <cstring>
#include <cmath>
#include <map>
#include <string>
#include <algorithm>
#include <cstdio>
#include <vector>
#include <cctype>

namespace {
ImDrawList* d; ImVec2 origin; float scale=1;
ImFont* font; ImFont* bold; ImFont* iconFont;
constexpr float textScale=1.15f;
float designWidth=1136;
float communityScrollY=0;
bool captureMode=false;
float contentOffset=0, pageProgress=1;
int previousPage=-1;
std::map<std::string,float> motion;
std::map<std::string,std::string> bindings;
std::string bindingCapture;
std::vector<std::string> eventItems;
int selectedEvent=-1;
std::string toastText;
float toastRemaining=0;
float dt(){return std::min(ImGui::GetIO().DeltaTime,.05f);}
float ease(float current,float target,float speed=18){return current+(target-current)*(1-std::exp(-speed*dt()));}
float animate(const std::string& id,float target,float speed=18,float initial=-9999){
 if(captureMode)return target;
 auto it=motion.find(id);if(it==motion.end())it=motion.emplace(id,initial==-9999?target:initial).first;
 return it->second=ease(it->second,target,speed);
}
ImU32 blend(ImU32 a,ImU32 b,float t){auto x=ImGui::ColorConvertU32ToFloat4(a),y=ImGui::ColorConvertU32ToFloat4(b);return ImGui::ColorConvertFloat4ToU32({x.x+(y.x-x.x)*t,x.y+(y.y-x.y)*t,x.z+(y.z-x.z)*t,x.w+(y.w-x.w)*t});}
void notify(const std::string& text){if(!captureMode){toastText=text;toastRemaining=2.2f;}}

int page=0, sub=0; bool advanced=false;
std::map<std::string,bool> switches;
std::map<std::string,float> values;
std::map<std::string,int> choices;
char search[128]={}, eventName[128]={}, editor[16384]={};
const ImU32 text=IM_COL32(198,196,196,255), muted=IM_COL32(108,106,110,255), red=IM_COL32(194,35,69,255);
const char* basic[]={"Player","Weapons","Vehicle","Aimbot","Visuals","MH Settings","Premium Menus","Community Menus","Global Settings"};
const char* adv[]={"Executor","Dumper","Triggers","Global Settings"};
ImVec2 P(float x,float y){return {origin.x+x*scale,origin.y+(y+contentOffset)*scale};}
void rect(float x,float y,float w,float h,ImU32 c,float r=0){d->AddRectFilled(P(x,y),P(x+w,y+h),c,r*scale);}
void border(float x,float y,float w,float h,ImU32 c=IM_COL32(36,34,37,180),float r=10){d->AddRect(P(x,y),P(x+w,y+h),c,r*scale);}
void line(float x,float y,float x2,float y2,ImU32 c,float thick=1){d->AddLine(P(x,y),P(x2,y2),c,thick*scale);}
void label(float x,float y,const char* s,ImU32 c=text,bool strong=false,float size=16){d->AddText(strong?bold:font,size*scale*textScale,P(x,y),c,s);}
void center(float x,float y,float w,float h,const char* s,ImU32 c=text,bool strong=false){ImFont* f=strong?bold:font;ImVec2 sz=f->CalcTextSizeA((16*textScale)*scale,10000,0,s);d->AddText(f,(16*textScale)*scale,{P(x+w/2,y+h/2).x-sz.x/2,P(x,y+h/2).y-sz.y/2},c,s);}
bool hit(const std::string& id,float x,float y,float w,float h){
 ImGui::SetCursorScreenPos(P(x,y));bool clicked=ImGui::InvisibleButton(id.c_str(),{w*scale,h*scale},ImGuiButtonFlags_EnableNav);
 if(ImGui::IsItemHovered())ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
 if(ImGui::IsItemFocused()&&ImGui::GetIO().NavVisible)border(x-2,y-2,w+4,h+4,IM_COL32(157,63,86,200),5);
 return clicked;
}
void gradient(float x,float y,float w,float h,bool selected,float radius=8){
  rect(x,y,w,h,selected?IM_COL32(65,25,35,255):IM_COL32(23,22,24,220),radius);
  int first=d->VtxBuffer.Size;
  d->AddRectFilled(P(x,y),P(x+w,y+h),IM_COL32_WHITE,radius*scale);
  for(int i=first;i<d->VtxBuffer.Size;i++){
    auto& v=d->VtxBuffer[i];float t=(v.pos.x-P(x,y).x)/(w*scale);
    int rr=selected?int(111-91*t):int(27-10*t),g=selected?int(39-22*t):int(26-10*t),b=selected?int(55-32*t):int(27-10*t);
    unsigned alpha=(v.col>>24)*(selected?255:200)/255;
    v.col=IM_COL32(rr,g,b,alpha);
  }
}
void glyph(float x,float y,unsigned code,ImU32 c,float size=18) {
  char utf8[4]={char(0xe0|(code>>12)),char(0x80|((code>>6)&63)),char(0x80|(code&63)),0};
  ImVec2 box=iconFont->CalcTextSizeA(size*scale,10000,0,utf8);
  d->AddText(iconFont,size*scale,{P(x+7,y+7).x-box.x/2,P(x,y+7).y-box.y/2},c,utf8);
}
void brand(float x,float y,ImU32 c){
  // Three inset facets measured from the recurring triangular brand mark.
  ImVec2 outer[]={P(x+6.5f,y),P(x+14,y+12),P(x+11,y+14),P(x+1,y+14),P(x-1,y+11),P(x+4,y+1)};
  d->AddConvexPolyFilled(outer,6,c);
  ImU32 dark=IM_COL32(38,19,25,210);
  line(x+6.5f,y+3,x+6.5f,y+9,dark,1.5f);line(x+6.5f,y+9,x+2.5f,y+11,dark,1.5f);line(x+6.5f,y+9,x+11,y+11,dark,1.5f);
}
void icon(float x,float y,int kind,ImU32 c){
  if(kind==1||kind==2){brand(x,y,c);return;}
  if(kind==7){d->AddCircleFilled(P(x+7,y+7),7*scale,c);glyph(x+1,y+1,0xf121,IM_COL32(35,33,35,255),10);return;}
  if(kind==9){rect(x-1,y-1,16,15,c,4);line(x+3,y+3,x+6,y+6,IM_COL32(45,35,39,255),1.4f);line(x+6,y+6,x+3,y+9,IM_COL32(45,35,39,255),1.4f);line(x+8,y+9,x+11,y+9,IM_COL32(45,35,39,255),1.4f);return;}
  unsigned code=kind==0||kind==4?0xf007:kind==3?0xf54c:kind==5?0xf0ad:kind==6?0xf521:kind==8?0xf013:kind==10?0xf187:0xf233;
  glyph(x,y,code,c,17);
}
bool button(const std::string& id,float x,float y,float w,const char* s,bool accent=false,float h=36){
  bool clicked=hit(id,x,y,w,h),hover=ImGui::IsItemHovered();gradient(x,y,w,h,accent);border(x,y,w,h,hover?IM_COL32(76,47,56,255):IM_COL32(39,36,38,140),5);
  float hoverAmount=animate("hover/"+id,hover?1.f:0.f,15);
  float press=animate("press/"+id,ImGui::IsItemActive()?1.f:0.f,25);
  if(hoverAmount>.01f)rect(x,y,w,h,IM_COL32(132,53,75,int(24*hoverAmount)),5);
  if(press>.01f)rect(x+1,y+1,w-2,h-2,IM_COL32(8,4,6,int(85*press)),5);
  ImU32 c=blend(accent?red:text,accent?IM_COL32(245,68,108,255):IM_COL32(235,228,231,255),hoverAmount);
  if(clicked){
    if(id=="heal"||id=="armor"||id=="revive"||id=="lock"||id=="flip"||id=="repair"||id=="turn")notify(std::string(s)+" - UI preview");
    if(id.rfind("menu",0)==0)notify("Menu selected - UI preview");
    if(id=="run")notify("Run button preview");if(id=="dump")notify("Dump button preview");if(id=="save")notify("Save button preview");
  }
  unsigned code=0;
  if(!strcmp(s,">>"))code=0xf101;else if(!strcmp(s,"[]"))code=0xf15b;else if(!strcmp(s,"@"))code=0xf2ea;else if(!strcmp(s,"/"))code=0xf0ad;
  if(code){glyph(x+w/2-7,y+h/2-7,code,c,19);return clicked;}
  if(!strcmp(s,"Basic"))code=0xf1b2;else if(!strcmp(s,"Advanced"))code=0xf0e7;
  else if(!strcmp(s,"Dump"))code=0xf019;else if(!strcmp(s,"Save"))code=0xf15b;else if(!strcmp(s,"Reset"))code=0xf2f1;else if(!strcmp(s,"Add"))code=0xf055;else if(!strcmp(s,"Remove"))code=0xf057;
  if(code){float labelSize=(!strcmp(s,"Basic")||!strcmp(s,"Advanced"))?15.5f:18.4f;float tw=bold->CalcTextSizeA(labelSize,10000,0,s).x;float start=x+(w-tw-25)/2;glyph(start,y+h/2-7,code,c,14);d->AddText(bold,labelSize*scale,P(start+25,y+h/2-labelSize/2),c,s);}
  else if(!strcmp(s,"Heal")||!strcmp(s,"Armor")||!strcmp(s,"Revive")){
    float tw=bold->CalcTextSizeA(18.4f,999,0,s).x;float start=x+(w-tw-17)/2;label(start,y+h/2-9,s,c,true,16);glyph(start+tw+5,y+h/2-5,0xf013,c,10);
  }else center(x,y,w,h,s,c,true);
  return clicked;
}
void toggle(const std::string& id,float x,float y,float w,const char* title,bool initial=false){
  if(!switches.count(id))switches[id]=initial;
  bool& v=switches[id];bool subdued=id.rfind("vis",0)==0&&id.find("enabled")==std::string::npos&&!switches[id.substr(0,4)+"enabled"];if(hit(id,x,y,w,28))v=!v;
  label(x,y+7,title,v?text:muted,true,16);
  float amount=animate("toggle/"+id,v?1.f:0.f,22);float tx=x+w-28;rect(tx,y+10,27,15,blend(IM_COL32(30,29,31,255),subdued?IM_COL32(49,48,51,255):IM_COL32(232,40,81,255),amount),8);
  d->AddCircleFilled(P(tx+8+11*amount,y+17.5f),4.5f*scale,blend(IM_COL32(87,86,89,255),IM_COL32(255,245,249,255),amount));
}
void slider(const std::string& id,float x,float y,float w,const char* title,float initial,float lo,float hi){
  if(!values.count(id))values[id]=initial;float& v=values[id];
  label(x,y+5,title,muted,true,16);float sx=x+w*.60f,sw=w*.40f;
  hit(id,sx,y,sw,28);if(ImGui::IsItemActive())v=std::clamp((ImGui::GetIO().MousePos.x-P(sx,y).x)/(sw*scale),0.f,1.f)*(hi-lo)+lo;
  if(ImGui::IsItemHovered()){
    ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
    v=std::clamp(v+ImGui::GetIO().MouseWheel*(hi-lo)/100,lo,hi);
  }
  if(ImGui::IsItemFocused()){
    float step=(hi-lo)/100;
    if(ImGui::IsKeyPressed(ImGuiKey_LeftArrow))v=std::max(lo,v-step);
    if(ImGui::IsKeyPressed(ImGuiKey_RightArrow))v=std::min(hi,v+step);
  }
  float thumb=animate("slider/"+id,v,24);if(ImGui::IsItemActive())motion["slider/"+id]=thumb=v;
  char s[32];snprintf(s,sizeof(s),id=="dpi"?"%.0f":id.find("lifetime")!=std::string::npos?"%.1fs":"%.1f",v);label(sx-46,y+5,s,muted,true,15);
  line(sx,y+14,sx+sw,y+14,IM_COL32(38,37,40,255),3);
  d->AddCircleFilled(P(sx+sw*(thumb-lo)/(hi-lo),y+14),3*scale,IM_COL32(220,218,222,255));
}
void key(float x,float y,float w,const char* title,const char* value){
 std::string id="binding/"+std::to_string(page)+"/"+std::to_string(sub)+"/"+std::to_string(int(y));
 if(!bindings.count(id))bindings[id]=value;
 bool editing=bindingCapture==id;
 std::string shown=editing?"Press a key...":bindings[id];
 float width=bold->CalcTextSizeA(14*textScale,999,0,shown.c_str()).x+16;
 if(hit(id,x+w-width,y+4,width,24))bindingCapture=id;
 if(editing){
   for(int k=ImGuiKey_NamedKey_BEGIN;k<ImGuiKey_NamedKey_END;k++){
     if(k>=ImGuiKey_MouseLeft&&k<=ImGuiKey_MouseWheelY)continue;
     if(ImGui::IsKeyPressed(ImGuiKey(k),false)){
       if(k!=ImGuiKey_Escape){bindings[id]=ImGui::GetKeyName(ImGuiKey(k));notify("Key binding updated");}
       bindingCapture.clear();break;
     }
   }
 }
 label(x,y+4,title,muted,true,16);rect(x+w-width,y+7,width,20,editing?IM_COL32(65,29,40,255):IM_COL32(24,23,25,255),2);label(x+w-width+8,y+8,shown.c_str(),editing?text:muted,true,14);
}
void combo(const std::string& id,float x,float y,float w,const char* title,const char* const* opts,int n){
  label(x,y+6,title,muted,true,16);float bx=x+w*.51f,bw=w*.49f;int& c=choices[id];
  if(button(id,bx,y,bw,opts[c],false,29))ImGui::OpenPopup(id.c_str());
  line(bx+bw-19,y+13,bx+bw-15,y+17,muted,1.2f);line(bx+bw-15,y+17,bx+bw-11,y+13,muted,1.2f);
  ImGui::SetNextWindowPos(P(bx,y+30));ImGui::SetNextWindowSize({bw*scale,0});
  bool open=ImGui::IsPopupOpen(id.c_str());float fade=animate("popup/"+id,open?1.f:0.f,26,0);
  ImGui::PushStyleVar(ImGuiStyleVar_Alpha,.3f+.7f*fade);
  if(ImGui::BeginPopup(id.c_str())){ImGui::SetWindowFontScale(scale);for(int i=0;i<n;i++)if(ImGui::Selectable(opts[i],c==i)){c=i;notify(std::string(title)+": "+opts[i]);}ImGui::EndPopup();}ImGui::PopStyleVar();
}
void input(const char* id,float x,float y,float w,float h,char* buf,size_t len,const char* hint){
  rect(x,y,w,h,IM_COL32(24,23,25,180),8);border(x,y,w,h);
  ImGui::SetCursorScreenPos(P(x+12,y+9));ImGui::SetNextItemWidth((w-24)*scale);
  ImGui::PushStyleColor(ImGuiCol_FrameBg,{0,0,0,0});ImGui::InputTextWithHint(id,hint,buf,len);ImGui::PopStyleColor();
  if(!strcmp(hint,"Search"))glyph(x+w-30,y+16,0xf2f1,muted,16);
}
void card(float x,float y,float w,float h,const char* title,bool active=true,bool help=true){rect(x,y,w,h,IM_COL32(12,12,13,135),12);border(x,y,w,h);rect(x,y,w,53,IM_COL32(25,24,25,195),11);rect(x,y+39,w,14,IM_COL32(25,24,25,195));icon(x+18,y+20,2,active?red:muted);label(x+46,y+17,title,active?text:IM_COL32(157,153,155,255),true);float tw=bold->CalcTextSizeA(16*textScale,10000,0,title).x;if(help)label(x+46+tw+2,y+17,"(?)",IM_COL32(143,32,56,255),true,13);}
void tabs(const char* const* names,int n){
 float x=286,w=(designWidth-308-(n-1)*10)/n;
 for(int i=0;i<n;i++){
   std::string id="tab"+std::to_string(i);float tx=x+i*(w+10);bool clicked=hit(id,tx,22,w,46);if(clicked)sub=i;
   gradient(tx,22,w,46,sub==i);float tabHover=animate("tab-hover/"+std::to_string(page)+"/"+std::to_string(i),ImGui::IsItemHovered()?1.f:0.f);if(tabHover>.01f)rect(tx,22,w,46,IM_COL32(139,57,80,int(20*tabHover)),8);border(tx,22,w,46,IM_COL32(44,38,41,145),8);
   ImU32 color=sub==i?red:muted;const char* name=names[i];float size=17;float tw=bold->CalcTextSizeA(size,10000,0,name).x;float start=tx+(w-tw-23)/2;
   int kind=(!strcmp(name,"Settings"))?8:(!strcmp(name,"Weapons")||!strcmp(name,"Vehicle")||!strcmp(name,"Vehicles"))?2:(!strcmp(name,"Community"))?6:0;
   unsigned code=!strcmp(name,"Triggers")?0xf233:!strcmp(name,"Event Logger")?0xf126:!strcmp(name,"Event Blocker")?0xf0e3:!strcmp(name,"Free")?0xf3ff:0;
   if(code)glyph(start,38,code,color,13);else if(kind==0)glyph(start,38,0xf007,color,12);else if(kind==8)glyph(start,38,0xf013,color,13);else if(kind==6)glyph(start,38,0xf521,color,14);else brand(start,38,color);
   d->AddText(bold,size*scale,P(start+23,36),color,name);
 }
}
void settings(){const char* tab[]={"Settings"};tabs(tab,1);const char* names[]={"Net Event Bypass","Stream Files","Custom Keybind","Client Events","Panic Key","Block Input","DPI Scale","Extended Integration","Disable Watermark","Streamproof"};for(int i=0;i<10;i++){float x=286+(i%2)*406,y=91+(i/2)*121;card(x,y,394,107,names[i],i!=1&&i!=9);if(i==2||i==4)key(x+18,y+59,358,"Keybind",i==2?"INSERT":"PRIOR");else if(i==6)slider("dpi",x+18,y+59,358,"DPI Scale",100,100,200);else toggle(std::string(advanced?"advancedSettings":"basicSettings")+std::to_string(i),x+18,y+59,358,"Enabled",i==0||i==5||(advanced&&(i==3||i==7)));}rect(286,696,394,12,IM_COL32(22,21,22,190),10);}
void player(){
 const char* tab[]={"Player"};tabs(tab,1);card(276,108,404,420,"Globals");float x=294,w=368;
 toggle("god",x,171,w,"Godmode");toggle("semi",x,203,w,"Semi-Godmode");
 button("heal",x,248,118,"Heal",false,42);button("armor",x+125,248,118,"Armor",false,42);button("revive",x+250,248,118,"Revive",false,42);
 toggle("noclip",x,288,w,"Noclip");glyph(x+w-46,299,0xf013,muted,11);slider("noclipSpeed",x,321,w,"Noclip Speed",1,0,10);
 toggle("freecam",x,347,w,"Freecam");glyph(x+w-46,358,0xf013,muted,11);slider("freecamSpeed",x,382,w,"Freecam Speed",1,0,10);
 toggle("collision",x,412,w,"No Collision");toggle("headshot",x,447,w,"No Headshot");toggle("roll",x,481,w,"Fake Roll");
}
void weapons(){const char* tab[]={"Weapons"};tabs(tab,1);card(286,108,398,158,"Globals");toggle("recoil",304,164,362,"No Recoil & Spread");toggle("reload",304,194,362,"Fast Reload");toggle("ammo",304,224,362,"Freeze Ammo");}
void vehicle(){const char* tab[]={"Vehicle"};tabs(tab,1);card(286,108,398,236,"Globals");toggle("vehicleGod",304,164,362,"Godmode");button("lock",304,204,362,"Lock / Unlock",true);button("flip",304,250,114,"Flip",true);button("repair",428,250,114,"Repair",true);button("turn",552,250,114,"Turn on",true);toggle("tires",304,299,362,"Bulletproof Tires");}
void aimbot(){const char* tab[]={"Players","Peds","Vehicles"};tabs(tab,3);std::string k="aim"+std::to_string(sub);card(286,108,398,366,"Globals");label(638,125,"n/a",muted,true,14);toggle(k+"enabled",304,170,362,"Toggler",true);key(304,211,362,"Keybind","RBUTTON");const char* sel[]={"Fov","Distance"};combo(k+"selection",304,245,362,"Selection Mode",sel,2);const char* ignore[]={"Dead, Invisible","Dead","None"};combo(k+"ignore",304,289,362,"Ignore",ignore,3);toggle(k+"visibility",304,328,362,"Check Visibility");toggle(k+"range",304,360,362,"Respect Weapon Range",true);toggle(k+"line",304,394,362,"ESP Line To Target");slider(k+"distance",304,431,362,"Max Distance",958,0,2000);
card(700,108,414,337,"Settings");const char* bone[]={"Head","Neck","Chest"};combo(k+"bone",718,179,378,"Bone",bone,3);slider(k+"sx",718,217,378,"Smoothness X",5,0,20);slider(k+"sy",718,252,378,"Smoothness Y",5,0,20);const char* types[]={"Linear","Ease In","Ease Out"};combo(k+"type",718,289,378,"Smoothing Type",types,3);rect(718,335,378,100,IM_COL32(29,29,34,255),5);border(718,335,378,100,IM_COL32(49,48,55,255),5);for(int i=1;i<5;i++)line(725+i*73,343,725+i*73,430,IM_COL32(39,39,44,255));line(725,429,800,343,IM_COL32(95,143,186,255),2);line(800,343,1088,343,IM_COL32(95,143,186,255),2);label(1038,414,types[choices[k+"type"]],muted,true,14);
card(286,490,398,215,"FOV Settings");slider(k+"fov",304,556,362,"FOV",50,0,180);toggle(k+"show",304,589,362,"Show Fov");key(304,624,362,"FOV +- Keybinds","n/a   / n/a");slider(k+"step",304,656,362,"FOV Slider Step",5,0,20);card(700,490,414,139,"Trigger Bot",false);label(1068,507,"n/a",muted,true,14);toggle(k+"trigger",718,551,378,"Enabled");key(718,584,378,"Trigger Keybind","XBUTTON1");}
void colorSwatch(const std::string& id,float x,float y,float rgba[4]) {
 ImU32 c=ImGui::ColorConvertFloat4ToU32({rgba[0],rgba[1],rgba[2],1});
 for(int i=3;i>0;i--)border(x-i,y-i,15+i*2,15+i*2,ImGui::ColorConvertFloat4ToU32({rgba[0],rgba[1],rgba[2],.07f*(4-i)}),4+i);
 rect(x,y,15,15,IM_COL32(32,32,34,255),4);border(x,y,15,15,IM_COL32(91,88,92,220),4);rect(x+3,y+3,9,9,c,2);
 if(hit(id,x-3,y-3,21,21))ImGui::OpenPopup(id.c_str());
 if(ImGui::BeginPopup(id.c_str())){ImGui::ColorPicker4("##picker",rgba);ImGui::EndPopup();}
}
void preview(float x,float y,float w,float h){
 center(x-15,y-51,w+30,28,"Username",text,true);
 bool wide=designWidth>=1400;label(wide?x-97:x-20,wide?y-5:y-28,"Distance",text,true,15);
 line(x+w*.5f,y-16,x+w,y-16,IM_COL32(190,176,57,255),3);
 for(int i=0;i<4;i++){float px=x+(i%2)*w,py=y+(i/2)*h,dx=i%2?-29:29,dy=i/2?-60:60;line(px,py,px+dx,py,IM_COL32(188,18,41,255),2);line(px,py,px,py+dy,IM_COL32(188,18,41,255),2);}
 line(x-16,y+h/2,x-16,y+h,IM_COL32(39,229,50,255),4);line(x+w*.5f,y+h+15,x+w,y+h+15,IM_COL32(86,126,228,255),3);
}
void visuals(){
 const char* tab[]={"Local","Players","Peds","Vehicles"};tabs(tab,4);std::string k="vis"+std::to_string(sub);
 static float white[4]={.7f,.7f,.7f,1};
 if(sub==0){card(286,108,398,278,"Globals",false);label(638,125,"n/a",muted,true,14);toggle(k+"enabled",304,164,362,"Toggler");toggle(k+"skeleton",304,194,362,"Skeleton",true);label(304,233,"Skeleton Color",muted,true,15);colorSwatch(k+"skeletonColor",650,231,white);slider(k+"thickness",304,254,362,"Skeleton Thickness",2,0,5);toggle(k+"impacts",304,284,362,"Bullet Impacts");label(304,323,"Bullet Color",muted,true,15);colorSwatch(k+"bulletColor",650,321,white);slider(k+"lifetime",304,344,362,"Bullet Lifetime",6.2f,0,10);return;}
 float col=std::min(390.f,(designWidth-528)/2);float right=286+col+14;
 card(286,108,col,443,"Globals",false);label(286+col-44,125,"n/a",muted,true,14);
 toggle(k+"enabled",304,164,col-36,"Toggler");toggle(k+"box",304,198,col-36,"Box",true);
 const char* boxes[]={"Filled, Corners","Full Box","Corners"},*texts[]={"Username, Di...","Username","Distance"},*bars[]={"Health, Armo...","Health","Armor"},*ign[]={"Dead","None"};
 combo(k+"boxStyle",304,240,col-36,"Box Settings",boxes,3);combo(k+"text",304,282,col-36,"Text Settings",texts,3);combo(k+"bars",304,324,col-36,"Bar Settings",bars,3);combo(k+"ignore",304,366,col-36,"Ignore Settings",ign,2);
 toggle(k+"invisible",304,408,col-36,"Highlight Invisible");toggle(k+"sight",304,442,col-36,"Weapon Line Of Sight");slider(k+"maxdist",304,480,col-36,"Max Distance",300,0,1500);
 card(286,574,col,109,"Visuals");slider(k+"thick",304,633,col-36,"Skeleton Thickness",2,0,5);
 card(right,108,col,443,"Colors");
 const char* colors[]={"Box","Box Filled","Box Corner","Friend Box Corner","Skeleton","Text","Health Bar","Armor Bar","Ammunition Bar","Invisible Color","Weapon Line of Sight"};
 static float rgba[11][4]={{0,0,0,1},{0,0,0,1},{1,0,0,1},{0,1,0,1},{1,0,0,1},{1,1,1,1},{0,1,0,1},{.3f,.5f,1,1},{.8f,.8f,.2f,1},{1,1,0,1},{1,1,0,1}};
 for(int i=0;i<11;i++){label(right+18,174+i*34,colors[i],muted,true,15);colorSwatch(k+"color"+std::to_string(i),right+col-34,174+i*34,rgba[i]);}
 float px=right+col+(designWidth>=1400?205:66);preview(px,164,designWidth>=1400?164:100,368);
}
void community(){const char* tab[]={"Free","Community"};tabs(tab,2);ImGui::SetCursorScreenPos(P(286,78));ImGui::BeginChild("menuScroll",{828*scale,642*scale},false,ImGuiWindowFlags_NoBackground);d=ImGui::GetWindowDrawList();communityScrollY=ImGui::GetScrollY();float scroll=communityScrollY/scale;const char* names[]={"Lynx_8.1","Strata_1.0","Lynx_10.0","InSec_1.0","HoaX_2.0","TiagoMenu_4.1"};for(int i=0;i<6;i++){float y=78+i*107-scroll;card(286,y,398,94,names[i],true,false);button("menu"+std::to_string(i),636,y,48,">>",true,46);glyph(304,y+64,0xf073,text,14);label(328,y+62,"Expiration Date",text,true,15);label(620,y+62,"NEVER",red,true,15);}ImGui::SetCursorPos({0,650*scale});ImGui::Dummy({1,1});ImGui::EndChild();d=ImGui::GetWindowDrawList();}
void executor(){rect(286,22,770,696,IM_COL32(26,25,27,170),12);border(286,22,770,696);label(308,36,"1",muted,false,14);line(334,24,334,718,IM_COL32(37,35,39,150));ImGui::SetCursorScreenPos(P(346,34));ImGui::PushStyleColor(ImGuiCol_FrameBg,{0,0,0,0});ImGui::InputTextMultiline("##editor",editor,sizeof(editor),{696*scale,670*scale},ImGuiInputTextFlags_AllowTabInput);ImGui::PopStyleColor();button("run",1068,22,46,">>",true,215);if(button("clear",1068,251,46,"[]",true,215))editor[0]=0;if(button("reset",1068,480,46,"@",false,114)){editor[0]=0;notify("Editor reset");}if(button("tools",1068,608,46,"/",false,110))ImGui::OpenPopup("editor-tools");if(ImGui::BeginPopup("editor-tools")){if(ImGui::MenuItem("Insert sample text")){strcpy_s(editor,"-- UI preview only\n");}if(ImGui::MenuItem("Clear editor"))editor[0]=0;ImGui::EndPopup();}}
void dumper(){input("##search",286,22,268,47,search,sizeof(search),"Search");border(286,22,268,632);rect(568,22,546,696,IM_COL32(25,24,26,190),12);border(568,22,546,696);center(568,22,546,696,"No file selected / File Empty :(",muted,true);button("dump",286,670,130,"Dump",false,48);button("save",424,670,130,"Save",false,48);}
void triggers(){
 const char* tab[]={"Triggers","Event Logger","Event Blocker"};tabs(tab,3);
 if(sub==0){input("##search",286,114,268,47,search,sizeof(search),"Search");border(286,114,268,604);}
 else if(sub==1){
   toggle("logger",298,119,244,"Enabled");toggle("autoreset",298,147,244,"Auto Reset",true);
   if(button("loggerReset",298,187,244,"Reset",false,40)){search[0]=0;notify("Logger preview reset");}
   input("##search",286,254,268,47,search,sizeof(search),"Search");border(286,254,268,464);gradient(566,114,548,46,false);border(566,114,548,46);label(582,128,"Client > Server",text,true);
 }else{
   input("##search",286,114,408,47,search,sizeof(search),"Search");border(286,114,408,604);toggle("blocker",710,117,386,"Enabled");input("##event",710,154,386,42,eventName,sizeof(eventName),"Event Name");
   if(button("add",710,208,188,"Add",false,41)){
     std::string value=eventName;size_t first=value.find_first_not_of(" \t");size_t last=value.find_last_not_of(" \t");
     if(first==std::string::npos)notify("Enter an event name");
     else{value=value.substr(first,last-first+1);auto it=std::find(eventItems.begin(),eventItems.end(),value);if(it==eventItems.end()){eventItems.push_back(value);selectedEvent=int(eventItems.size())-1;notify("Added to the preview list");}else{selectedEvent=int(it-eventItems.begin());notify("Already in the preview list");}}
   }
   if(button("remove",908,208,188,"Remove",false,41)){
      auto it=std::find(eventItems.begin(),eventItems.end(),std::string(eventName));int index=it!=eventItems.end()?int(it-eventItems.begin()):selectedEvent;
      if(index>=0&&index<int(eventItems.size())){eventItems.erase(eventItems.begin()+index);selectedEvent=-1;eventName[0]=0;notify("Removed from the preview list");}else notify("Select an entry to remove");
   }
   ImGui::SetCursorScreenPos(P(298,174));ImGui::BeginChild("event-list",{384*scale,530*scale},false,ImGuiWindowFlags_NoBackground);d=ImGui::GetWindowDrawList();float sy=ImGui::GetScrollY()/scale;int visible=0;
   auto lower=[](std::string value){for(auto& c:value)c=char(std::tolower(static_cast<unsigned char>(c)));return value;};
   for(int i=0;i<int(eventItems.size());i++){
      if(!std::string(search).empty()&&lower(eventItems[i]).find(lower(search))==std::string::npos)continue;
      if(button("event-entry"+std::to_string(i),298,174+visible*42-sy,380,eventItems[i].c_str(),selectedEvent==i,36)){selectedEvent=i;strcpy_s(eventName,eventItems[i].c_str());}
      visible++;
   }
   ImGui::SetCursorPos({0,float(visible*42)*scale});ImGui::Dummy({1,1});ImGui::EndChild();d=ImGui::GetWindowDrawList();
 }
}
void background(){
 const float w=designWidth,h=740,r=24;
 auto colorAt=[](float xx,float yy){float v=expf(-((xx/330)*(xx/330)+(yy/265)*(yy/265)))*.82f;float glow=expf(-powf((xx-730)/260,2)-powf(yy/170,2))*.18f;
 float bottom=expf(-powf((xx-700)/260,2)-powf((yy-740)/200,2));
 float base=(!advanced&&(page==0||page==1||page==3||(page==4&&sub==0)))?17:10;
 return IM_COL32(int(base+113*v+52*glow+7*bottom),int(base+55*v+22*glow+3*bottom),int(base+65*v+28*glow+4*bottom),255);};
 for(float yy=0;yy<h;yy+=4){float dy=yy<r?r-yy:yy>h-r?yy-(h-r):0;float inset=dy>0?r-sqrtf(std::max(0.f,r*r-dy*dy)):0;
 for(float xx=inset;xx<w-inset;xx+=32){float x2=std::min(xx+32,w-inset);d->AddRectFilledMultiColor(P(xx,yy),P(x2,yy+4),colorAt(xx,yy),colorAt(x2,yy),colorAt(x2,yy+4),colorAt(xx,yy+4));}}
 line(264,2,264,738,IM_COL32(53,43,48,120));
 // Reconstructed logo outline: compact rounded bowl with a diagonal leg and red facets.
 line(114,44,137,44,IM_COL32_WHITE,6);
 d->AddBezierCubic(P(137,44),P(151,44),P(151,60),P(136,60),IM_COL32_WHITE,6*scale);
 line(132,59,148,78,IM_COL32_WHITE,6);
 ImVec2 upper[]={P(114,57),P(120,57),P(126,64),P(114,64)};d->AddConvexPolyFilled(upper,4,red);
 ImVec2 lower[]={P(114,72),P(126,72),P(132,79),P(114,79)};d->AddConvexPolyFilled(lower,4,red);
}
}
void SetupUI(){
 auto& io=ImGui::GetIO();ImFontConfig cfg;cfg.OversampleH=3;cfg.OversampleV=2;
 font=io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\arialbd.ttf",18.4f,&cfg);bold=font;
 if(!font)font=bold=io.Fonts->AddFontDefault();io.FontDefault=font;
 static const ImWchar range[]={0xf000,0xf8ff,0};ImFontConfig icons;icons.FontDataOwnedByAtlas=false;icons.OversampleH=3;icons.OversampleV=2;
 iconFont=io.Fonts->AddFontFromMemoryTTF((void*)iconFontData,sizeof(iconFontData),20,&icons,range);
 auto& st=ImGui::GetStyle();st.WindowPadding={0,0};st.FramePadding={0,0};st.PopupRounding=6;st.FrameRounding=4;st.ScrollbarSize=5;
 st.Colors[ImGuiCol_Text]={.77f,.76f,.76f,1};st.Colors[ImGuiCol_Header]={.34f,.10f,.16f,1};st.Colors[ImGuiCol_HeaderHovered]={.45f,.13f,.21f,1};st.Colors[ImGuiCol_PopupBg]={.08f,.07f,.09f,1};
}
void DrawUI(){
 ImVec2 display=ImGui::GetIO().DisplaySize;scale=std::min(display.x/1136,display.y/740);designWidth=display.x/scale;origin={0,(display.y-740*scale)/2};contentOffset=0;
 ImGui::SetNextWindowPos({0,0});ImGui::SetNextWindowSize(display);
 ImGui::Begin("Screenshot UI",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoScrollWithMouse|ImGuiWindowFlags_NoScrollbar);
 ImGui::SetScrollY(0);ImGui::SetScrollX(0);ImGui::SetWindowFontScale(scale);d=ImGui::GetWindowDrawList();background();
 const char** names=advanced?adv:basic;int n=advanced?4:9;
 float selectedY=animate("navigation-y",120.f+page*55,19);
 gradient(20,selectedY,228,49,true,10);
 for(int i=0;i<n;i++){
   float y=120+i*55;if(hit("nav"+std::to_string(i),20,y,228,49)){page=i;sub=0;bindingCapture.clear();}
   float hovered=animate("nav-hover/"+std::to_string(i),ImGui::IsItemHovered()?1.f:0.f,16);
   if(hovered>.01f)rect(20,y,228,49,IM_COL32(117,51,71,int(28*hovered)),10);
   float selected=animate("nav-color/"+std::to_string(i),page==i?1.f:0.f,20);
   ImU32 c=blend(text,red,selected);icon(42,y+16,advanced?(i==3?8:i+9):i,c);label(68,y+14,names[i],c,true,16);
 }
 rect(20,653,220,65,IM_COL32(28,24,27,180),12);border(20,653,220,65);
 if(button("basic",30,663,94,"Basic",!advanced,45)){advanced=false;page=0;sub=0;bindingCapture.clear();}
 if(button("advanced",132,663,98,"Advanced",advanced,45)){advanced=true;page=0;sub=0;bindingCapture.clear();}
 int token=(advanced?100:0)+page*8+sub;
 if(previousPage!=token){pageProgress=0;previousPage=token;}
 pageProgress=captureMode?1.f:ease(pageProgress,1.f,22);contentOffset=(1-pageProgress)*10;
 if(advanced){if(page==0)executor();else if(page==1)dumper();else if(page==2)triggers();else settings();}
 else{switch(page){case 0:player();break;case 1:weapons();break;case 2:vehicle();break;case 3:aimbot();break;case 4:visuals();break;case 5:settings();break;case 6:case 7:community();break;case 8:settings();break;}}
 contentOffset=0;
 // Caption buttons are inside the same native client surface as the reference panel.
 bool minimize=hit("host-minimize",designWidth-67,3,26,17);float mh=animate("host-min-hover",ImGui::IsItemHovered()?1.f:0.f);
 rect(designWidth-67,3,26,17,IM_COL32(95,57,71,int(mh*100)),4);line(designWidth-58,13,designWidth-50,13,muted,1.3f);if(minimize)RequestHostMinimize();
 bool close=hit("host-close",designWidth-37,3,26,17);float ch=animate("host-close-hover",ImGui::IsItemHovered()?1.f:0.f);
 rect(designWidth-37,3,26,17,IM_COL32(181,35,67,int(ch*180)),4);line(designWidth-28,8,designWidth-20,15,muted,1.3f);line(designWidth-20,8,designWidth-28,15,muted,1.3f);if(close)RequestHostClose();
 if(toastRemaining>0&&!captureMode){
   toastRemaining=std::max(0.f,toastRemaining-dt());float alpha=std::min(1.f,toastRemaining/.25f);
   ImDrawList* saved=d;d=ImGui::GetForegroundDrawList();float y=680+(1-alpha)*6;
   rect(designWidth-370,y,342,40,IM_COL32(37,22,29,int(245*alpha)),8);border(designWidth-370,y,342,40,IM_COL32(148,47,77,int(180*alpha)),8);label(designWidth-354,y+12,toastText.c_str(),IM_COL32(222,205,211,int(255*alpha)),true,14);d=saved;
 }
 ImGui::End();
}
void SetCaptureMode(bool capture){captureMode=capture;}
int SceneCount(){return 16;}
const char* SceneName(int i){static const char* names[]={"01-player","02-weapons","03-vehicle","04-aimbot","05-visuals-local","06-visuals-players","07-visuals-peds","08-visuals-vehicles","09-community","10-settings-basic","11-executor","12-dumper","13-triggers","14-event-logger","15-event-blocker","16-settings-advanced"};return names[std::clamp(i,0,15)];}
void SetScene(int i){static const int pages[]={0,1,2,3,4,4,4,4,7,8,0,1,2,2,2,3};i=std::clamp(i,0,15);advanced=i>=10;page=pages[i];sub=(i>=5&&i<=7)?i-4:(i>=13&&i<=14)?i-12:i==8?1:0;}
void PrepareInteractionTest(int frame){
    // Use the real ImGui input path, including popup selection, color controls and scrolling.
    static const ImVec2 points[]={
      {650,188},{615,335},{100,199},{180,685},{420,90},{100,254},{680,45},{980,45},{800,175},
      {80,685},{100,309},{580,259},{540,307},{100,364},{656,238},{1100,600},{595,45},{880,249},{1100,600},{100,529},{700,500},
      {180,685},{100,254},{980,45},{800,229},{1000,229},{100,309},{620,286},{620,286},{585,528},{600,528}
    };
    int action=frame/6,phase=frame%6;if(action>=31)return;
    auto& io=ImGui::GetIO();
    if(phase==1){io.AddMousePosEvent(points[action].x,points[action].y);if(action==20||action==30)io.AddMouseWheelEvent(0,action==20?-5:1);else if(action!=28)io.AddMouseButtonEvent(0,true);}
    if(phase==2&&action!=20&&action!=28&&action!=30)io.AddMouseButtonEvent(0,false);
    if(phase==3&&action==4)io.AddInputCharactersUTF8("UI preview only");
    if(phase==3&&action==8)io.AddInputCharactersUTF8("example:event");
    if(action==28){if(phase==3)io.AddKeyEvent(ImGuiKey_F6,true);if(phase==4)io.AddKeyEvent(ImGuiKey_F6,false);}
    if(action==29){if(phase==3)io.AddKeyEvent(ImGuiKey_RightArrow,true);if(phase==4)io.AddKeyEvent(ImGuiKey_RightArrow,false);}
}
int InteractionCheckCount(){return 31;}
int InteractionFrameCount(){return 186;}
bool AnyPopup(){return ImGui::IsPopupOpen("",ImGuiPopupFlags_AnyPopupId|ImGuiPopupFlags_AnyPopupLevel);}
 bool CheckInteractionTest(int frame){
    if(frame%6!=5)return true;
    switch(frame/6){
    case 0:return switches["god"]&&motion["toggle/god"]>0&&motion["toggle/god"]<1;
    case 1:return values["noclipSpeed"]>5;
    case 2:return !advanced&&page==1&&motion["navigation-y"]>120&&motion["navigation-y"]<175;
    case 3:return advanced&&page==0;
    case 4:return std::string(editor)=="UI preview only";
    case 5:return page==2;
    case 6:return sub==1;
    case 7:return sub==2;
    case 8:return std::string(eventName)=="example:event";
    case 9:return !advanced&&page==0;
    case 10:return page==3;
    case 11:return AnyPopup();
    case 12:return choices["aim0selection"]==1;
    case 13:return page==4&&sub==0;
    case 14:return AnyPopup();
    case 15:return !AnyPopup();
    case 16:return sub==1;
    case 17:return AnyPopup();
    case 18:return !AnyPopup();
    case 19:return page==7;
    case 20:return communityScrollY>0;
    case 21:return advanced&&page==0;
    case 22:return page==2;
    case 23:return sub==2;
    case 24:return eventItems.size()==1&&eventItems[0]=="example:event";
    case 25:return eventItems.empty();
    case 26:return page==3;
    case 27:return !bindingCapture.empty();
    case 28:return bindingCapture.empty()&&bindings["binding/3/0/271"]=="F6";
    case 29:motion["tested-slider-before"]=values["dpi"];return values["dpi"]>100;
    case 30:return values["dpi"]>motion["tested-slider-before"];
    default:return true;
    }
}
