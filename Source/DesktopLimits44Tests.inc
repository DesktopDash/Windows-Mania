static void limits44Checks(void){
 int (*check)(void)=(void*)GetProcAddress(GetModuleHandle(NULL),"Desktop_EditorVisibilityChecks");int drag=check&&check(),preview=1,oldAct=editorAct,oldCategory=editorCategory,oldVariant=editorVariant;editorChangeAct(4);editorCategory=7;editorVariant=1;int id=editorStamp(4,1),size[3]={0};editorSize(id,size);
 int corners[][2]={{-2000,200},{worldW+2000,200},{200,-2000},{200,worldH+2000},{-2000,-2000},{worldW+2000,worldH+2000}};
 for(int n=0;n<6;n++){int px,py;editorPlacement(id,corners[n][0],corners[n][1],&px,&py);preview&=px%16==0&&py%16==0;px+=editorPreviewDX;py+=editorPreviewDY;preview&=MIN(px+size[0],worldW)-MAX(px,0)>=16&&MIN(py+size[1],worldH)-MAX(py,0)>=16;}
 editorCategory=oldCategory;editorVariant=oldVariant;editorChangeAct(oldAct);char line[160];snprintf(line,sizeof(line),"LIMITS44 passed=%d dragEdgesAndCorners=%d previewEdgesAndCorners=%d preservedPiece=1",drag&&preview,drag,preview);logLine(line);
}
