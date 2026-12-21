// Independent postconditions for a base or upgraded play, including target and pile changes.
// Card values come from the catalog verified against the user's desktop archive.
int d=c->damage,m=c->magic,block=c->block;
int paid=c->cost<0?10:c->cost;
int hp=100,energyAfter=10-paid,blockAfter=block;
switch(id){
    case C_BODY_SLAM:case C_ENTRENCH:b.p.block=13;break;
    case C_HEAVY_BLADE:case C_LIMIT_BREAK:b.p.str=3;break;
    case C_REAPER:b.p.hp=40;break;
    case C_FEED:b.e[0].f.hp=1;break;
    case C_HEADBUTT:b.disc[b.discN++]=C_DEFEND;break;
    case C_EXHUME:b.burnt[b.burntN++]=C_DEFEND;break;
    case C_DROP_KICK:b.e[0].f.vuln=1;break;
    case C_FIEND_FIRE:case C_SECOND_WIND:case C_SEVER_SOUL:
        b.hand[b.handN++]=C_WOUND;b.hand[b.handN++]=C_DEFEND;break;
    case C_ARMAMENTS:case C_DUAL_WIELD:case C_TRUE_GRIT:case C_BURNING_PACT:
        b.hand[b.handN++]=C_STRIKE;break;
}
for(int j=0;j<6;j++)b.draw[b.drawN++]=C_DEFEND;
PLAY(card);
CHECK((!b.pick||id==C_WARCRY)&&b.cardsThisTurn==1+(id==C_HAVOC));
switch(id){
    case C_STRIKE:case C_BLUDGEON:case C_CLEAVE:case C_CARNAGE:case C_CLASH:
    case C_BLOOD_FOR_BLOOD:case C_SEARING_BLOW:case C_IRON_WAVE:hp-=d;break;
    case C_GHOSTLY_ARMOR:case C_DEFEND:case C_IMPERVIOUS:case C_SENTINEL:CHECK(block>0);break;
    case C_ARMAMENTS:CHECK(LEVEL(b.hand[0])==1);break;
    case C_ANGER:hp-=d;CHECK(b.discN==2&&b.disc[0]==card);break;
    case C_BARRICADE:CHECK(b.barricade);break;
    case C_BASH:hp-=d;CHECK(b.e[0].f.vuln==m);break;
    case C_BATTLE_TRANCE:CHECK(b.noDraw&&b.handN==m);break;
    case C_BERSERK:CHECK(b.berserk&&b.p.vuln==m);break;
    case C_BLOODLETTING:CHECK(b.p.hp==77);energyAfter+=m;break;
    case C_BODY_SLAM:hp-=13;blockAfter=13;break;
    case C_BRUTALITY:CHECK(b.brutality&&c->innate==level);break;
    case C_BURNING_PACT:CHECK(b.burntN==1&&b.handN==m);break;
    case C_CLOTHESLINE:hp-=d;CHECK(b.e[0].f.weak==m);break;
    case C_COMBUST:CHECK(b.combust==m&&b.combustHP==1);break;
    case C_CORRUPTION:CHECK(!card_cost(&b,C_DEFEND)&&card_cost(&b,C_STRIKE)==1);break;
    case C_DARK_EMBRACE:CHECK(b.dark==1);break;
    case C_DEMON_FORM:CHECK(b.demon==m);break;
    case C_DISARM:CHECK(b.e[0].f.str==-m);break;
    case C_DOUBLE_TAP:CHECK(b.twice==m);break;
    case C_DROP_KICK:hp-=d*3/2;energyAfter++;CHECK(b.handN==1);break;
    case C_DUAL_WIELD:CHECK(b.handN==m+1&&b.hand[m]==C_STRIKE);break;
    case C_ENTRENCH:blockAfter=26;break;
    case C_EVOLVE:CHECK(b.evolve==m);break;
    case C_EXHUME:CHECK(b.handN==1&&b.hand[0]==C_DEFEND);break;
    case C_FEED:hp=0;CHECK(r.maxhp==80+m&&b.p.hp==80+m);break;
    case C_FEEL_NO_PAIN:CHECK(b.feel==m);break;
    case C_FIEND_FIRE:hp-=2*d;CHECK(b.burntN==3);break;
    case C_FIRE_BREATHING:CHECK(b.fire==m);break;
    case C_FLAME_BARRIER:CHECK(b.flame==m);break;
    case C_FLEX:CHECK(b.flex==m&&b.p.str==m);break;
    case C_HAVOC:blockAfter=5;CHECK(b.burntN==1&&b.burnt[0]==C_DEFEND);break;
    case C_HEADBUTT:hp-=d;CHECK(b.drawN==7&&b.draw[6]==C_DEFEND);break;
    case C_HEAVY_BLADE:hp-=d+3*m;break;
    case C_HEMOKINESIS:hp-=d;CHECK(b.p.hp==80-m);break;
    case C_IMMOLATE:hp-=d;CHECK(b.discN==2&&b.disc[0]==C_BURN);break;
    case C_INFERNAL_BLADE:CHECK(b.handN==1&&card_def(b.hand[0])->type==T_ATTACK&&!card_cost(&b,b.hand[0]));break;
    case C_INFLAME:CHECK(b.p.str==m);break;
    case C_INTIMIDATE:CHECK(b.e[0].f.weak==m);break;
    case C_JUGGERNAUT:CHECK(b.jugger==m);break;
    case C_LIMIT_BREAK:CHECK(b.p.str==6);break;
    case C_METALLICIZE:CHECK(b.metal==m);break;
    case C_OFFERING:CHECK(b.handN==m&&b.p.hp==74);energyAfter+=2;break;
    case C_PERFECTED_STRIKE:hp-=d+m;break;
    case C_POMMEL_STRIKE:hp-=d;CHECK(b.handN==m);break;
    case C_POWER_THROUGH:CHECK(b.handN==2&&b.hand[0]==C_WOUND&&b.hand[1]==C_WOUND);break;
    case C_PUMMEL:case C_SWORD_BOOMERANG:hp-=m*d;break;
    case C_RAGE:CHECK(b.rage==m);break;
    case C_RAMPAGE:hp-=d;CHECK(card_damage(&b,b.disc[0],0)==d+m);break;
    case C_REAPER:hp-=d;CHECK(b.p.hp==40+d);break;
    case C_RECKLESS_CHARGE:case C_WILD_STRIKE:{
        hp-=d;int found=0;
        for(int j=0;j<b.drawN;j++)found+=b.draw[j]==(id==C_WILD_STRIKE?C_WOUND:C_DAZED);
        CHECK(found==1&&b.drawN==7);break;}
    case C_RUPTURE:CHECK(b.rupture==m);break;
    case C_SECOND_WIND:blockAfter=2*block;CHECK(b.burntN==2);break;
    case C_SEEING_RED:energyAfter+=2;break;
    case C_SEVER_SOUL:hp-=d;CHECK(b.burntN==2);break;
    case C_SHOCKWAVE:CHECK(b.e[0].f.weak==m&&b.e[0].f.vuln==m);break;
    case C_SHRUG_IT_OFF:CHECK(b.handN==1);break;
    case C_SPOT_WEAKNESS:CHECK(b.p.str==m);break;
    case C_THUNDER_CLAP:hp-=d;CHECK(b.e[0].f.vuln==1);break;
    case C_TRUE_GRIT:CHECK(!b.handN&&b.burntN==1);break;
    case C_TWIN_STRIKE:hp-=2*d;break;
    case C_UPPERCUT:hp-=d;CHECK(b.e[0].f.weak==m&&b.e[0].f.vuln==m);break;
    case C_WARCRY:
        if(level){CHECK(b.pick==PICK_WAR&&choose_card(&b,1));}
        CHECK(b.handN==m-1&&b.drawN==7-m);break;
    case C_WHIRLWIND:hp-=10*d;break;
    default:CHECK(0);
}
CHECK(b.e[0].f.hp==hp);
CHECK(b.energy==energyAfter&&b.p.block==blockAfter);
