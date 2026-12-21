// Native popup regression fixtures only. Production menus use Windows'
// placement and hit testing without changing item direction during tracking.
static int settingsCascade12Active;
static void settingsCascade12Timer(void);
static HMENU settingsMenuParent(HMENU root,HMENU child){
 for(int i=0;i<GetMenuItemCount(root);i++){HMENU sub=GetSubMenu(root,i);if(!sub)continue;if(sub==child)return root;HMENU parent=settingsMenuParent(sub,child);if(parent)return parent;}return NULL;
}
static int settingsCascadeDirection(RECT menu,RECT parent){return menu.left<parent.left;}
