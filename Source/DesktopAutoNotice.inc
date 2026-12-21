// Brief, interruptible attention to a committed elevated destination.
static int autoNoticeInput(EntityPlayer*p,AutoRoamer*a){
 int appropriate=(a->goal==AUTO_PLATFORM||a->goal==AUTO_SUPPORT||a->goal==AUTO_RING)&&a->y<autoFoot(p)-48;
 if(!p->onGround||!appropriate||p->state!=Player_State_Ground||a->liftRole||a->pushWindow||a->behavior){a->noticeUntil=0;return 0;}
 if(a->target>=0&&RSDK_GET_ENTITY_GEN(a->target)->classID!=a->cls){a->noticeUntil=0;return 0;}
 if(!a->noticeUntil){if(frames<a->nextNotice||abs(p->groundVel)>fixed(2)||autoThreat(p))return 0;a->noticeUntil=frames+45+autoRandom(a,31);a->nextNotice=frames+900+autoRandom(a,901);a->until=MAX(a->until,a->noticeUntil+120);}
 if(frames>=a->noticeUntil||(frames%12==0&&autoThreat(p))){a->noticeUntil=0;return 0;}
 p->left=p->groundVel>0x3000;p->right=p->groundVel<-0x3000;p->up=abs(p->groundVel)<=0x3000;p->jumpPress=p->jumpHold=false;return 1;
}
