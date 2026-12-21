// The retail Encore shuffle assumes a finite stock roster and a compatible
// characterFlags mask. Desktop actors have independent slots, so never enter
// that rejection loop here. Shuffle a bounded native character pool instead.
int Desktop_RandomMonitor(EntityPlayer*owner){
 if(!ready)return 0;
 if(!owner||owner->classID!=Player->classID||Desktop_IsOpponent(owner)||owner->isTransforming){RSDK.PlaySfx(Player->sfxSwapFail,false,255);return 1;}
 EntityPlayer*actors[DESKTOP_ACTOR_COUNT];int count=0,ownerIndex=-1,ids[DESKTOP_ACTOR_COUNT];
 for(int n=0;n<DESKTOP_ACTOR_COUNT;n++){EntityPlayer*p=RSDK_GET_ENTITY(n,Player);if(p->classID!=Player->classID||Desktop_IsOpponent(p)||!p->visible||p->deathType||p->state==Player_State_Death||p->state==Player_State_Drown||p->state==Player_State_Static||p->isTransforming)continue;if((boss.kind||nativeBossParentActive())&&p!=owner)continue;actors[count]=p;if(p==owner)ownerIndex=count;count++;}
 if(!count||ownerIndex<0){RSDK.PlaySfx(Player->sfxSwapFail,false,255);return 1;}
 int pool[5]={ID_SONIC,ID_TAILS,ID_KNUCKLES,ID_MIGHTY,ID_RAY};for(int n=4;n>0;n--){int j=RSDK.Rand(0,n+1),tmp=pool[n];pool[n]=pool[j];pool[j]=tmp;}for(int n=0;n<count;n++)ids[n]=pool[n%5];
 if(ids[ownerIndex]==owner->characterID){int alternative=(ownerIndex+1)%5;ids[ownerIndex]=pool[alternative];if(alternative<count)ids[alternative]=owner->characterID;}
 Entity*context=SceneInfo->entity;uint16 contextSlot=SceneInfo->entitySlot;
 for(int n=0;n<count;n++){EntityPlayer*p=actors[n];if(p->characterID==ids[n])continue;int ground=p->onGround,inputSidekick=p->sidekick;StateMachine(input)=p->stateInput;Vector2 position=p->position,velocity=p->velocity;int rings=p->rings,lives=p->lives,slot=RSDK.GetEntitySlot(p);SceneInfo->entity=(Entity*)p;SceneInfo->entitySlot=slot;Player_ChangeCharacter(p,ids[n]);p->position=position;p->velocity=velocity;p->rings=rings;p->lives=lives;p->sidekick=inputSidekick;p->stateInput=input;p->state=ground?Player_State_Ground:Player_State_Air;p->onGround=ground;p->nextAirState=p->nextGroundState=StateMachine_None;p->angle=p->rotation=p->collisionMode=0;p->controlLock=0;p->outerbox=p->innerbox=NULL;if(slot>0&&slot<DESKTOP_ACTOR_COUNT)characterClimbs[slot]=(DesktopClimbContext){0};else if(!slot)climbWrite((DesktopClimbContext){0});Player_UpdatePhysicsState(p);RSDK.SetSpriteAnimation(p->aniFrames,ground?ANI_IDLE:ANI_JUMP,&p->animator,true,0);if(slot<4)globals->playerID=(globals->playerID&~(0xffu<<(slot*8)))|(ids[n]<<(slot*8));EntityExplosion*fx=CREATE_ENTITY(Explosion,INT_TO_VOID(EXPLOSION_ENEMY),position.x,position.y);fx->drawGroup=Zone->objectDrawGroup[1];}
 SceneInfo->entity=context;SceneInfo->entitySlot=contextSlot;RSDK.PlaySfx(ItemBox->sfxPowerDown,false,255);return 1;
}
