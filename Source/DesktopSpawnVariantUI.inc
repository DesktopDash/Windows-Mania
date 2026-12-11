// The UI consumes a snapshot of names/counts; it never calls game logic from its thread.
static int spawnVariantCountSelected(SpawnDialog*d,int item){int count=0;for(int v=0;v<d->variantCounts[item];v++)count+=!(d->variantExcluded[item][v>>3]&(1<<(v&7)));return count;}
static int spawnListMaster(HWND list,int row){LVITEMA item={0};item.mask=LVIF_PARAM;item.iItem=row;return row>=0&&SendMessageA(list,LVM_GETITEMA,0,(LPARAM)&item)?(int)item.lParam:-1;}
static void spawnDialogFree(SpawnDialog*d){if(d->catalog){for(int n=0;n<DEBUGMODE_OBJECT_COUNT;n++)free(d->catalog->labels[n]);free(d->catalog);}free(d);}
typedef struct{SpawnDialog*d;HWND parent;int item,row,test;}SpawnVariantPopup;
static void spawnVariantPopupRead(HWND h,SpawnVariantPopup*p){
 HWND list=GetDlgItem(h,201);memset(p->d->variantExcluded[p->item],0,RANDOM_VARIANT_BYTES);int any=0;
 for(int v=0;v<p->d->variantCounts[p->item];v++){int checked=ListView_GetCheckState(list,v);any|=checked;if(!checked)p->d->variantExcluded[p->item][v>>3]|=1<<(v&7);}
 p->d->excluded[p->item]=!any;ListView_SetCheckState(GetDlgItem(p->parent,104),p->row,any);
}
static LRESULT CALLBACK spawnVariantPopupProc(HWND h,UINT msg,WPARAM wp,LPARAM lp){
 SpawnVariantPopup*p=(void*)GetWindowLongPtr(h,GWLP_USERDATA);if(msg==WM_NCCREATE){p=((CREATESTRUCT*)lp)->lpCreateParams;SetWindowLongPtr(h,GWLP_USERDATA,(LONG_PTR)p);}
 switch(msg){case WM_CREATE:{HWND list=spawnControl(h,WC_LISTVIEWA,"",WS_TABSTOP|LVS_REPORT|LVS_NOCOLUMNHEADER|LVS_SINGLESEL,10,10,320,236,201);ListView_SetExtendedListViewStyle(list,LVS_EX_CHECKBOXES|LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER);LVCOLUMNA col={0};col.mask=LVCF_WIDTH;col.cx=296;ListView_InsertColumn(list,0,&col);
  for(int v=0;v<p->d->variantCounts[p->item];v++){char fallback[40];snprintf(fallback,sizeof(fallback),"Variant %d",v+1);LVITEMA item={0};item.mask=LVIF_TEXT;item.iItem=v;item.pszText=p->d->catalog&&p->d->catalog->labels[p->item]?p->d->catalog->labels[p->item][v]:fallback;ListView_InsertItem(list,&item);ListView_SetCheckState(list,v,!(p->d->variantExcluded[p->item][v>>3]&(1<<(v&7))));}
  spawnControl(h,"BUTTON","All",WS_TABSTOP,10,256,72,28,202);spawnControl(h,"BUTTON","None",WS_TABSTOP,90,256,72,28,203);spawnControl(h,"BUTTON","Done",WS_TABSTOP|BS_DEFPUSHBUTTON,250,256,80,28,IDOK);if(p->test)PostMessage(h,WM_APP+122,0,0);return 0;}
 case WM_APP+122:for(int v=0;v<p->d->variantCounts[p->item];v++)ListView_SetCheckState(GetDlgItem(h,201),v,v==0);SendMessage(h,WM_COMMAND,IDOK,0);return 0;
 case WM_COMMAND:if(LOWORD(wp)==202||LOWORD(wp)==203){for(int v=0;v<p->d->variantCounts[p->item];v++)ListView_SetCheckState(GetDlgItem(h,201),v,LOWORD(wp)==202);return 0;}if(LOWORD(wp)==IDOK||LOWORD(wp)==IDCANCEL){spawnVariantPopupRead(h,p);DestroyWindow(h);return 0;}break;
 case WM_CLOSE:spawnVariantPopupRead(h,p);DestroyWindow(h);return 0;
 }return DefWindowProcA(h,msg,wp,lp);
}
static void spawnVariantPopup(HWND parent,SpawnDialog*d,int row){
 HWND list=GetDlgItem(parent,104);int item=spawnListMaster(list,row);if(item<0||item>=d->rows||d->variantCounts[item]<2)return;
 WNDCLASSA wc={0};wc.lpfnWndProc=spawnVariantPopupProc;wc.hInstance=GetModuleHandle(NULL);wc.lpszClassName="WindowsManiaSpawnVariants";wc.hCursor=LoadCursor(NULL,IDC_ARROW);wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);RegisterClassA(&wc);
 RECT r={0,0,340,296},anchor;AdjustWindowRect(&r,WS_POPUP|WS_CAPTION|WS_SYSMENU,0);ListView_GetSubItemRect(list,row,1,LVIR_BOUNDS,&anchor);POINT at={anchor.right,anchor.bottom};ClientToScreen(list,&at);int width=r.right-r.left,height=r.bottom-r.top;MONITORINFO mi={sizeof(mi)};GetMonitorInfo(MonitorFromPoint(at,MONITOR_DEFAULTTONEAREST),&mi);at.x=CLAMP(at.x-width,mi.rcWork.left,MAX(mi.rcWork.left,mi.rcWork.right-width));at.y=CLAMP(at.y,mi.rcWork.top,MAX(mi.rcWork.top,mi.rcWork.bottom-height));
 SpawnVariantPopup popup={d,parent,item,row,d->selfTest};HWND h=CreateWindowExA(WS_EX_TOOLWINDOW,wc.lpszClassName,d->labels[item],WS_POPUP|WS_CAPTION|WS_SYSMENU,at.x,at.y,width,height,parent,NULL,wc.hInstance,&popup);if(!h)return;
 EnableWindow(parent,FALSE);if(!d->selfTest)ShowWindow(h,SW_SHOW);SetFocus(GetDlgItem(h,201));MSG msg;while(IsWindow(h)){int result=GetMessage(&msg,NULL,0,0);if(result<=0){if(!result)PostQuitMessage((int)msg.wParam);break;}if(!IsDialogMessage(h,&msg)){TranslateMessage(&msg);DispatchMessage(&msg);}}
 if(IsWindow(h))DestroyWindow(h);if(IsWindow(parent)){EnableWindow(parent,TRUE);if(!d->selfTest)SetForegroundWindow(parent);SetFocus(list);}
}
static int spawnVariantsNotify(HWND h,SpawnDialog*d,NMHDR*n,LRESULT*out){
 HWND list=GetDlgItem(h,104);*out=0;
 if(n->code==NM_CLICK){NMITEMACTIVATE*click=(void*)n;if(click->iSubItem==1){spawnVariantPopup(h,d,click->iItem);return 1;}}
 if(n->code==LVN_KEYDOWN){NMLVKEYDOWN*key=(void*)n;if(key->wVKey==VK_RIGHT){spawnVariantPopup(h,d,ListView_GetNextItem(list,-1,LVNI_SELECTED));return 1;}}
 if(n->code==LVN_ITEMCHANGED){NMLISTVIEW*changed=(void*)n;if((changed->uChanged&LVIF_STATE)&&(changed->uNewState&LVIS_STATEIMAGEMASK)==INDEXTOSTATEIMAGEMASK(2)){int item=spawnListMaster(list,changed->iItem);if(item>=0&&item<d->rows&&!spawnVariantCountSelected(d,item))memset(d->variantExcluded[item],0,RANDOM_VARIANT_BYTES);}return 0;}
 if(n->code==NM_CUSTOMDRAW){NMLVCUSTOMDRAW*draw=(void*)n;if(draw->nmcd.dwDrawStage==CDDS_PREPAINT){*out=CDRF_NOTIFYITEMDRAW;return 1;}if(draw->nmcd.dwDrawStage==CDDS_ITEMPREPAINT){*out=CDRF_NOTIFYSUBITEMDRAW;return 1;}if(draw->nmcd.dwDrawStage==(CDDS_ITEMPREPAINT|CDDS_SUBITEM)&&draw->iSubItem==1){int item=spawnListMaster(list,(int)draw->nmcd.dwItemSpec);if(item>=0&&item<d->rows&&d->variantCounts[item]>1){RECT r;ListView_GetSubItemRect(list,(int)draw->nmcd.dwItemSpec,1,LVIR_BOUNDS,&r);InflateRect(&r,-3,-1);DrawFrameControl(draw->nmcd.hdc,&r,DFC_SCROLL,DFCS_SCROLLDOWN);*out=CDRF_SKIPDEFAULT;return 1;}}}
 return 0;
}
