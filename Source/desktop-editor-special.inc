static bool editorHash(const uint32*hash,const char*name){uint32 expected[4];GenerateHashMD5(expected,(char*)name,strlen(name));return !memcmp(hash,expected,16);}
static void loadEditorFeatures(EditorAct&a){
 char path[128];snprintf(path,sizeof(path),"Data/Stages/%s/Scene%s.bin",a.folder,a.scene);FileInfo f;InitFileInfo(&f);if(!LoadFile(&f,path,FMODE_RB))return;
 if(ReadInt32(&f,false)!=RSDK_SIGNATURE_SCN){CloseFile(&f);return;}Seek_Cur(&f,16);char name[256];ReadString(&f,name);ReadInt8(&f);int layers=ReadInt8(&f);
 for(int l=0;l<layers;l++){ReadInt8(&f);ReadString(&f,name);Seek_Cur(&f,10);int bands=(uint16)ReadInt16(&f);Seek_Cur(&f,bands*6);for(int n=0;n<2;n++){uint32 length=ReadInt32(&f,false);Seek_Cur(&f,length);}}
 int objects=ReadInt8(&f);const int sizes[]={1,2,4,1,2,4,4,4,0,8,4,4};
 for(int o=0;o<objects;o++){
  uint32 hash[4];ReadBytes(&f,hash,16);int kind=editorHash(hash,"CorkscrewPath")?1:editorHash(hash,"PlaneSwitch")?2:editorHash(hash,"Water")?3:0;
  if(!kind&&(!strcmp(a.folder,"CPZ")||!strcmp(a.folder,"GHZ")||!strcmp(a.folder,"SPZ1")||!strcmp(a.folder,"SPZ2"))){const char*scripts[]={"TransportTube","BreakableWall","CollapsingPlatform","ForceUnstick","InvisibleBlock","SpinBooster","ForceSpin","SpikeLog","CableWarp","PathInverter"};for(const char*script:scripts)if(editorHash(hash,script)){kind=5;break;}}
  int count=ReadInt8(&f);struct Var{uint32 hash[4];int type;};std::vector<Var>vars;
  for(int v=1;v<count;v++){Var var;ReadBytes(&f,var.hash,16);var.type=ReadInt8(&f);if(var.type<0||var.type>=12){CloseFile(&f);return;}vars.push_back(var);}
  int entities=(uint16)ReadInt16(&f);
  for(int e=0;e<entities;e++){
   int sourceSlot=(uint16)ReadInt16(&f);EditorFeature item;item.type=kind;if(kind==5)item.a=sourceSlot;item.x=(int32)ReadInt32(&f,false)>>16;item.y=(int32)ReadInt32(&f,false)>>16;int filter=255,waterType=0,waterW=0,waterH=0,rgb=0;
   for(auto&v:vars){int value=0;if(v.type==8){int len=(uint16)ReadInt16(&f);Seek_Cur(&f,len*2);continue;}int size=sizes[v.type];ReadBytes(&f,&value,std::min(size,4));int valueY=0;if(size==8)ReadBytes(&f,&valueY,4);
    if(editorHash(v.hash,"filter"))filter=value;
    if(kind==5&&editorHash(hash,"TippingPlatform")&&editorHash(v.hash,"bossID"))item.d=value;
    if(kind==3){if(editorHash(v.hash,"type"))waterType=value;if(editorHash(v.hash,"size")){waterW=value>>16;waterH=valueY>>16;}if(editorHash(v.hash,"r"))rgb|=(value&255)<<16;if(editorHash(v.hash,"g"))rgb|=(value&255)<<8;if(editorHash(v.hash,"b"))rgb|=value&255;}
    if(kind==1){if(editorHash(v.hash,"period"))item.a=abs(value);if(editorHash(v.hash,"amplitude"))item.b=value;}
    if(kind==2){if(editorHash(v.hash,"flags"))item.a=value;if(editorHash(v.hash,"size"))item.b=value;if(editorHash(v.hash,"angle"))item.c=value;if(editorHash(v.hash,"onPath"))item.d=value;}
   }
   if(kind==3&&(filter&1)){
    item.c=!strcmp(a.folder,"CPZ")?1:!strcmp(a.folder,"AIZ")?2:0;
    if(waterType==0&&item.y<a.sourceHeight){item.type=3;item.x=0;item.a=a.sourceWidth;item.b=a.sourceHeight-item.y;a.water.push_back(item);}
    else if(waterType==1&&waterW>0&&waterH>0){item.type=3;item.x-=waterW/2;item.y-=waterH/2;item.a=waterW;item.b=waterH;item.d=0x1000000|rgb;a.water.push_back(item);}
    else if(waterType==2){item.type=4;a.water.push_back(item);}
   }else if((kind==5)&&(filter&1)){if(!editorHash(hash,"TippingPlatform")||item.d==0||item.d>2)a.features.push_back(item);}
   else if(kind&&(filter&1)&&item.a+(kind==2)>0&&item.b>0)a.features.push_back(item);
  }
 }
 CloseFile(&f);
}
static int placeEditorFeatures(EditorAct&a,const EditorStamp&s,uint16 owner,int tx,int ty,bool commit=true){int required=0;
 int left=s.sourceX*16,top=s.sourceY*16;
 if(!s.featureFlip){EditorFeature origin;origin.owner=owner;origin.type=7;origin.act=&a-acts;origin.x=tx*16;origin.y=ty*16;origin.a=left;origin.b=top;origin.c=s.w*16;origin.d=s.h*16;required++;if(commit)for(auto&slot:world.features)if(!slot.owner){slot=origin;break;}}

 for(auto f:a.water){
  if(f.type==3){int l=std::max(left,f.x),t=std::max(top,f.y),r=std::min(left+s.w*16,f.x+f.a),b=std::min(top+s.h*16,f.y+f.b);if(r<=l||b<=t)continue;if(t>f.y)f.d|=0x2000000;f.x=l;f.y=t;f.a=r-l;f.b=b-t;}
  else if(f.x<left||f.x>=left+s.w*16||f.y<top||f.y>=top+s.h*16)continue;
  f.x=tx*16+f.x-left;f.y=ty*16+f.y-top;if(f.type==3){int right=std::min(4096,f.x+f.a),bottom=std::min(1024,f.y+f.b);if(f.y<0)f.d|=0x2000000;f.x=std::max(0,f.x);f.y=std::max(0,f.y);f.a=right-f.x;f.b=bottom-f.y;if(f.a<=0||f.b<=0)continue;}else if(f.x<0||f.x>=4096||f.y<0||f.y>=1024)continue;f.owner=owner;f.act=&a-acts;required++;if(commit)for(auto&slot:world.features)if(!slot.owner){slot=f;break;}
 }

 for(auto f:a.features){
  if(f.type==5&&s.featureFlip)continue;
  int clipL=0,clipR=0;
  if(f.type==1){clipL=std::max(f.x-f.a/2,left);clipR=std::min(f.x+f.a/2,left+s.w*16);if(clipL>=clipR||f.y+abs(f.b)+24<top||f.y-abs(f.b)-24>=top+s.h*16)continue;clipL-=left;clipR-=left;}
  else if(f.x<left||f.x>=left+s.w*16||f.y<top||f.y>=top+s.h*16)continue;
  int x=f.x-left,y=f.y-top;if(s.featureFlip&1){x=s.w*16-x;if(f.type==2){f.a=((f.a&3)<<2)|((f.a>>2)&3);f.c=-f.c&255;}}if(s.featureFlip&2){y=s.h*16-y;if(f.type==1)f.b=-f.b;else f.c=128-f.c&255;}
  if(f.type==1){if(s.featureFlip&1){int old=clipL;clipL=s.w*16-clipR;clipR=s.w*16-old;}f.c=tx*16+clipL;f.d=tx*16+clipR;}
  f.x=tx*16+x;f.y=ty*16+y;f.owner=owner;f.act=&a-acts;
  required++;if(commit)for(auto&slot:world.features)if(!slot.owner){slot=f;break;}
 }
 return required;
}
extern "C" __declspec(dllexport) int Desktop_EditorFeatures(int*out,int capacity){int n=0;for(auto&f:world.features)if(f.owner&&f.type!=7&&n<capacity){int*p=out+n++*8;p[0]=f.owner;p[1]=f.type;p[2]=f.x;p[3]=f.y;p[4]=f.a;p[5]=f.b;p[6]=f.c;p[7]=f.d;}return n;}
extern "C" __declspec(dllexport) int Desktop_EditorSourceFeatures(int*out,int capacity){int n=0;for(auto&f:acts[currentAct].features)if(n<capacity){int*p=out+n++*8;p[0]=0;p[1]=f.type;p[2]=f.x;p[3]=f.y;p[4]=f.a;p[5]=f.b;p[6]=f.c;p[7]=f.d;}return n;}
extern "C" __declspec(dllexport) int Desktop_EditorSection(int id,int*out,int capacity){auto&a=acts[currentAct];if(id<0||id>=(int)a.stamps.size())return 0;int x=a.stamps[id].sourceX,n=0;for(int chunk:a.categories[4])if(a.stamps[chunk].sourceX==x&&n<capacity){out[n*2]=chunk;out[n*2+1]=a.stamps[chunk].sourceY;n++;}return n;}
extern "C" __declspec(dllexport) int Desktop_EditorForegroundPixel(int x,int y){
 x=periodicX(x);if(x<0||x>=4096||y<0||y>=1024)return 0;int cell=(x>>4)+(y>>4)*256;uint16 best=0;int layer=-1;
 for(int l=0;l<2;l++)eachCellTile(l,cell,[&](uint16 tile,uint8 act,uint16 owner,uint8 hidden){if(hidden||owner<best)return true;auto*b=getBank(act);if(!b)return true;int px=x&15,py=y&15;if(tile&1024)px=15-px;if(tile&2048)py=15-py;if(b->pixels[(tile&1023)*256+py*16+px]){best=owner;layer=l;}return true;});
 return layer==1;
}
// Recover corkscrew controls when opening layouts saved before controls were stored.
static void restoreEditorFeatures(){
 struct Bounds{int l=256,t=64,r=-1,b=-1,act=-1;};std::vector<Bounds>bounds(65536);std::vector<int>owners;
 for(int l=0;l<2;l++)for(int cell=0;cell<16384;cell++)eachCellTile(l,cell,[&](uint16 tile,uint8 act,uint16 owner,uint8 hidden){if(!owner||act>1)return true;auto&b=bounds[owner];if(b.act<0){b.act=act;owners.push_back(owner);}if(b.act!=act){b.act=99;return true;}b.l=std::min(b.l,cell&255);b.r=std::max(b.r,cell&255);b.t=std::min(b.t,cell/256);b.b=std::max(b.b,cell/256);return true;});
 for(int owner:owners){auto&b=bounds[owner];if(b.act>1||b.r-b.l>7||b.b-b.t>7)continue;bool has=false;for(auto&f:world.features)has|=f.owner==owner&&f.type!=7;if(has)continue;auto&a=acts[b.act];
  for(int id:a.categories[4]){auto&s=a.stamps[id];bool special=false;for(auto&f:a.features)if(f.type==1&&f.x+f.a/2>s.sourceX*16&&f.x-f.a/2<(s.sourceX+8)*16&&f.y+abs(f.b)+24>s.sourceY*16&&f.y-abs(f.b)-24<(s.sourceY+8)*16)special=true;if(!special)continue;
   int ml=8,mt=8,mr=-1,mb=-1;for(int l=0;l<2;l++)for(int y=0;y<8;y++)for(int x=0;x<8;x++)if(s.tiles[l][x+y*8]!=65535){ml=std::min(ml,x);mr=std::max(mr,x);mt=std::min(mt,y);mb=std::max(mb,y);}
   if(mr-ml!=b.r-b.l||mb-mt!=b.b-b.t)continue;bool equal=true;
   for(int l=0;l<2&&equal;l++)for(int y=mt;y<=mb&&equal;y++)for(int x=ml;x<=mr;x++){uint16 actual=65535;int cell=b.l+x-ml+(b.t+y-mt)*256;eachCellTile(l,cell,[&](uint16 t,uint8 act,uint16 o,uint8 hidden){if(o==owner)actual=t;return true;});if(actual!=s.tiles[l][x+y*8]){equal=false;break;}}
   if(equal){placeEditorFeatures(a,s,owner,b.l-ml,b.t-mt);break;}
  }
 }
}
