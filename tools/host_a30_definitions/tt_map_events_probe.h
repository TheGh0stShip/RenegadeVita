// Included inside the original provider fixture in script_autosave_probe.cpp.
// The objects are opaque. A registered script must call through ScriptCommands.
void CheckMapEvents(ScriptCommandsClass &original)
{
	struct Event {
		int count = 0, from = 0, to = 0, type = 0, data = 0;
		float delay = 0;
	};
	static Event sent;
	static int flat, spatial, tracks, timers, number, draws, enabled, weather, controls;
	static float health, shield, seconds;
	static Vector3 position;
	static std::string value;
	static ScriptClass *bounce;
	ScriptCommands commands = *original.Commands;
	commands.Get_Position = [](GameObject *obj){return Vector3(10,20,float(HandleID(obj)));};
	commands.Find_Object = Handle;
	commands.Get_ID = HandleID;
	commands.Get_Health = [](GameObject *){return health;};
	commands.Get_Shield_Strength = [](GameObject *){return shield;};
	commands.Get_Player_Type = [](GameObject *obj){return HandleID(obj) % 2;};
	commands.Get_A_Star = [](const Vector3 &p){return p.Z == 1 ? Handle(3) : nullptr;};
	commands.Get_The_Star = [](){return Handle(2);};
	commands.Get_Random = [](float a,float b){++draws; return (a+b)*0.5f;};
	commands.Get_Random_Int = [](int,int){return 42;};
	commands.Create_2D_Sound = [](const char *s){value=s; return ++flat;};
	commands.Create_Sound = [](const char *s,const Vector3 &p,GameObject *owner){
		Require(owner==Handle(1),s,"3D owner"); value=s; position=p; return ++spatial;
	};
	commands.Create_3D_Sound_At_Bone = [](const char *s,GameObject *owner,const char *bone){
		Require(owner==Handle(1),s,"bone owner"); value=std::string(s)+bone; return ++spatial;
	};
	commands.Start_Timer = [](GameObject *obj,ScriptClass *,float delay,int id){
		Require(obj==Handle(1),"timer","owner"); ++timers; seconds=delay; number=id;
	};
	commands.Set_Background_Music = [](const char *s){++tracks; value=s;};
	commands.Fade_Background_Music = [](const char *s,int out,int in){
		Require(out==4 && in==8,s,"fade timing"); ++tracks; value=s;
	};
	commands.Stop_Background_Music = [](){++tracks; value.clear();};
	commands.Send_Custom_Event = [](GameObject *from,GameObject *to,int type,int data,float delay){
		sent = {sent.count+1, HandleID(from), HandleID(to), type, data, delay};
		Require(sent.count<100,"relay","bounded synchronous nesting");
		if (bounce) bounce->Custom(to,type,data,from);
	};
	commands.Enable_HUD_Pokable_Indicator = [](GameObject *,bool on){enabled=on;};
	commands.Enable_Enemy_Seen = [](GameObject *,bool on){enabled=on;};
	commands.Enable_Spawner = [](int id,bool on){controls=on?id:0;};
	commands.Enable_Stealth = [](GameObject *o,bool on){controls=on?HandleID(o):0;};
	commands.Set_Is_Rendered = [](GameObject *o,bool on){controls=on?HandleID(o):0;};
	commands.Enable_Radar = [](bool on){controls=on;};
	commands.Set_Model = [](GameObject *o,const char *s){controls=HandleID(o);value=s;};
	commands.Set_Wind = [](float h,float s,float v,float time){
		Require(h==1 && s==2 && v==3 && time==1,"wind","values"); ++weather;
	};
	commands.Set_Clouds = [](float c,float g,float t){
		Require(c==0.75f && g==0.5f && t==1,"clouds","values"); ++weather;
	};
	commands.Set_Fog_Enable = [](bool on){enabled=on;};
	commands.Set_Fog_Range = [](float a,float b,float t){
		Require(enabled && a==10 && b==32 && t==1,"fog","range"); ++weather;
	};
	commands.Set_War_Blitz = commands.Set_Lightning = [](float i,float a,float b,float h,float d,float t){
		Require(i==0.5f && a==0 && b==1 && h==45 && d==1 && t==1,"storm","values"); ++weather;
	};
	commands.Set_Rain = commands.Set_Snow = commands.Set_Ash = [](float d,float t,bool prime){
		Require(prime && d==t,"precipitation","prime"); if(d>0) ++weather; else ++controls;
	};
	ScriptCommandsClass mock;
	mock.Commands = &commands;
	Require(Set_Script_Commands(&mock),"events","table");
	auto *obj=Handle(1), *other=Handle(2);
	std::set<std::string> names;
	auto make = [&](const char *name,const char *args,bool create=true){
		Script s(Create_Script(name),Destroy_Script);
		Require(bool(s),name,"factory");
		names.insert(name);
		s->Set_Parameters_String(args);
		s->Attach(obj);
		if(create) s->Created(obj);
		return s;
	};
	auto resume = [&](Script &s,const char *args){
		std::string name=s->Get_Name();
		auto fields=Save(*s);
		s.reset();
		s=make(name.c_str(),args,false);
		for(const auto &f:fields) Require(Load(*s,f.first,f.second),name.c_str(),"load");
		Require(!fields.empty() && Save(*s)==fields,name.c_str(),"saved state");
	};
	auto custom = [&](Script &s,int message=9,int data=7){
		s->Custom(obj,message,data,other);
	};
	auto check = [&](Script &s,bool good){Require(good,s->Get_Name(),"callback result");};
	auto expect = [&](Script &s,int to,int type,int data=0,int from=1,float delay=0){
		check(s,sent.count==1 && sent.to==to && sent.from==from && sent.type==type &&
			sent.data==data && sent.delay==delay);
		sent={};
	};
	flat=spatial=tracks=timers=draws=enabled=controls=weather=0;
	health=100; shield=20; sent={};
	auto s=make("JFW_2D_Sound_Startup","startup");
	check(s,flat==1 && value=="startup");
	for (const char *name:{"JFW_2D_Sound_Custom","JFW_3D_Sound_Custom","JFW_3D_Sound_Custom_2","JFW_3D_Sound_Custom_Bone"}) {
		s=make(name,"9,beep,1 2 3");
		flat=spatial=0;
		custom(s,8);
		check(s,!flat && !spatial);
		custom(s);
		check(s,flat+spatial==1 && value.find("beep")==0);
		if(std::strstr(name,"Bone")) check(s,value=="beep1 2 3");
		else if(spatial) check(s,position.Z==(std::strstr(name,"_2") ? 2 : 3));
	}
	for (auto event : {"Custom","Enter"}) {
		for(auto op : {"Set","Fade","Stop"}) {
			const bool zone=event[0]=='E';
			std::string name=std::string("JFW_")+op+"_Background_Music_On_"+event;
			s=make(name.c_str(),zone?"track,4,8":"9,track,4,8");
			tracks=0; value="previous";
			if(zone) s->Entered(obj,Handle(3)); else custom(s,8);
			check(s,!tracks);
			if(zone) s->Entered(obj,other); else custom(s);
			check(s,tracks==1 && value==(std::strcmp(op,"Stop")==0?"":"track"));
		}
	}
	for (const char *name:{"JFW_2D_Sound_Zone","JFW_3D_Sound_Zone"}) {
		s=make(name,"3,zone");
		flat=spatial=0; s->Entered(obj,other); check(s,!flat && !spatial);
		s->Entered(obj,Handle(3)); check(s,flat+spatial==1 && (!spatial || position.Z==3));
	}
	for(const char *name:{"JFW_Poke_Play_2D_Sound","JFW_Poke_Play_3D_Sound",
			"JFW_Poke_Play_2D_Sound_Timer","JFW_Poke_Play_3D_Sound_Timer"}) {
		const bool timed=std::strstr(name,"Timer");
		const bool positioned=std::strstr(name,"3D");
		auto args=positioned?"0,poke,1 2 3,4,18":"0,poke,4,18";
		s=make(name,args);
		timers=flat=spatial=0;
		s->Poked(obj,Handle(3)); check(s,!flat && !spatial);
		s->Poked(obj,other); check(s,flat+spatial==1 && spatial==positioned);
		if(timed) {
			check(s,timers==1 && seconds==4 && number==18);
			resume(s,args); s->Poked(obj,other); check(s,flat+spatial==1);
			s->Timer_Expired(obj,18);
		}
		s->Poked(obj,other); check(s,flat+spatial==2);
	}
	for(const char *name:{"JFW_2D_Sound_Damage","JFW_3D_Sound_Damage",
			"JFW_2D_Sound_Damage_Range","JFW_3D_Sound_Damage_Range"}) {
		const bool range=std::strstr(name,"Range");
		auto args=range?"hit,40,60,1 2 3":"hit,40,1 2 3";
		s=make(name,args); flat=spatial=0;
		health=40; s->Damaged(obj,other,1); check(s,flat+spatial==1);
		if(spatial) check(s,position.X==11 && position.Y==22 && position.Z==4);
		resume(s,args); s->Damaged(obj,other,1); check(s,flat+spatial==1);
		health=50; s->Damaged(obj,other,1); health=38; s->Damaged(obj,other,1);
		check(s,flat+spatial==(range?1:2));
		health=60; s->Damaged(obj,other,1); health=30; s->Damaged(obj,other,1);
		check(s,flat+spatial==(range?2:3));
	}
	for(const char *name:{"JFW_2D_Sound_Timer","JFW_3D_Sound_Timer","JFW_2D_Sound_Timer_Random",
			"JFW_3D_Sound_Timer_Random","JFW_2D_Sound_Timer_Health","JFW_Timer_Custom","JFW_Random_Custom"}) {
		const bool random=std::strstr(name,"Random");
		const bool hp=std::strstr(name,"Health");
		const bool audio=std::strstr(name,"Sound");
		const char *args=audio?(hp?"3,8,1,tick,25,35":(random?"2,4,8,1,tick,1 2 3":"3,8,1,tick,1 2 3")):
			(random?"7,5,8,2,4,1":"3,8,1,5,7,6");
		timers=draws=flat=spatial=0;
		s=make(name,args); check(s,timers==1 && seconds==3 && number==8);
		s->Timer_Expired(obj,5); check(s,timers==1 && !flat && !spatial && !sent.count);
		s->Timer_Expired(obj,8); check(s,timers==2 && draws==(random?2:0));
		if(!audio) expect(s,5,7,random?0:6);
		else check(s,flat+spatial==1 && value=="tick");
		if(spatial) check(s,position.Z==(random?3:4));
		if(hp){health=45; s->Timer_Expired(obj,8);check(s,flat==1 && timers==3);}
	}
	s=make("JFW_Created_Send_Custom","4,27"); expect(s,4,27);
	s=make("JFW_Startup_Custom","27,4"); expect(s,4,27);
	s=make("JFW_Startup_Custom_Self","27,11,3"); expect(s,1,27,11,1,3);
	s=make("JFW_Death_Send_Custom","4,27,11"); s->Killed(obj,other); expect(s,4,27,11);
	s=make("JFW_Death_Send_Custom_ID","4,27"); s->Killed(obj,other); expect(s,4,27,1);
	s=make("JFW_Damaged_Send_Custom","4,27"); s->Damaged(obj,other,23); expect(s,4,27);
	s=make("JFW_Damaged_Send_Custom_Amount","4,20,27,15");
	s->Damaged(obj,other,14); expect(s,4,20); s->Damaged(obj,other,15); expect(s,4,27);
	enabled=0;
	s=make("JFW_Enemy_Seen_Send_Custom","4,27"); check(s,enabled);
	s->Enemy_Seen(obj,other); expect(s,4,27,2);
	s=make("JFW_Send_Custom_On_Damage","27,4,28,5,60");
	health=40; s->Damaged(obj,other,1); check(s,!sent.count);
	health=39; s->Damaged(obj,other,1); expect(s,4,27);
	health=55; s->Damaged(obj,other,-16); expect(s,5,28);
	s=make("JFW_Custom_Send_Custom","9,27,11,4"); custom(s,8); custom(s); expect(s,4,27,11);
	for(const char *name:{"JFW_Custom_Multiple_Send_Custom","JFW_Custom_Multiple_Send_Custom_2"}) {
		const char *args="9,2,27,11,4";
		s=make(name,args); custom(s); custom(s,7); check(s,!sent.count);
		resume(s,args); custom(s); expect(s,4,27,11);
		custom(s); custom(s);
		if(std::strstr(name,"_2")) expect(s,4,27,11);
		else check(s,!sent.count);
	}
	s=make("JFW_Custom_Send_Random_Custom","9,27,11,4,42"); custom(s); check(s,!sent.count);
	s=make("JFW_Custom_Send_Random_Custom","9,27,11,4,43"); custom(s); expect(s,4,27,11);
	s=make("JFW_Custom_Send_Custom_Parameter","4,5,10"); custom(s,11); custom(s,10); expect(s,4,5,5);
	s=make("JFW_Delay_Custom","9,2.5,4"); custom(s); expect(s,4,9,7,2,2.5);
	s=make("JFW_Reflect_Custom_Delay","3.5"); custom(s); expect(s,2,9,7,1,3.5);
	s=make("JFW_Reflect_Custom",""); custom(s); expect(s,2,9,7);
	bounce=s.get(); custom(s); bounce=nullptr; check(s,sent.count==32); sent={};
	s=make("JFW_Zone_Send_Custom_Enter","0,31"); s->Entered(obj,other); expect(s,2,31);
	s=make("JFW_Zone_Send_Custom_Exit","2,33"); s->Exited(obj,other); expect(s,2,33);
	s=make("JFW_Send_Custom_Zone_Enter","31,7,33,8,0");
	s->Entered(obj,other); expect(s,2,31,7);
	s->Exited(obj,other); expect(s,2,33,8);
	s=make("JFW_Poke_Send_Custom","idle,9,4,27,11,1.25");
	s->Poked(obj,other); check(s,enabled && value=="idle" && !sent.count);
	custom(s,9,1); s->Poked(obj,other); s->Poked(obj,other);
	check(s,!enabled); expect(s,4,27,11,1,1.25f);
	s=make("JFW_Poke_Send_Custom_2","0,4,27,11"); s->Poked(obj,other); expect(s,4,27,11);
	s=make("JFW_Custom_Send_Custom_Multiple_IDs","1,2,3,4,5,6,7,8,9,27");
	custom(s); check(s,sent.count==8 && sent.to==8 && sent.type==27); sent={};
	auto ordered="1,2,3,4,5,6,7,8,11,12,13,14,15,16,17,18,9";
	s=make("JFW_Custom_Send_Customs",ordered); custom(s);
	check(s,sent.count==8 && sent.to==8 && sent.type==18); sent={};
	s=make("JFW_Custom_Send_Ordered_Customs",ordered);
	for(int i=0;i<9;++i){custom(s);expect(s,1+i%8,11+i%8);}
	auto all="5,9,0,0,0,0,0,0,27,11,4";
	s=make("JFW_Customs_Send_Custom",all); custom(s); resume(s,all);
	custom(s,5); custom(s,5); expect(s,4,27,11);
	s=make("JFW_Enable_Spawner_On_Custom","4,1,9"); custom(s); check(s,controls==4);
	s=make("JFW_Enable_Stealth_On_Custom","9,1"); custom(s); check(s,controls==1);
	s=make("JFW_Custom_Toggle_Visible","9,0"); custom(s); check(s,!controls);
	s=make("JFW_Custom_Toggle_Radar","9"); custom(s); check(s,controls==1);
	s=make("JFW_Set_Model_On_Custom","first,9"); custom(s); check(s,controls==1 && value=="first");
	s=make("JFW_Set_Model_On_Custom_Sender","9,second"); custom(s); check(s,controls==2 && value=="second");
	controls=weather=0;
	s=make("JFW_Fog_Custom","1,10,32,3,9"); custom(s);
	check(s,!weather && number==1 && seconds==3); s->Timer_Expired(obj,1); check(s,weather==1);
	s=make("JFW_Clouds_Custom","0.75,0.5,0,9"); custom(s); check(s,weather==2);
	s=make("JFW_War_Blitz_Custom","0.5,0,1,45,1,0,9"); custom(s); check(s,weather==3);
	s=make("JFW_Lightning_Custom","0.5,0,1,45,1,0,9"); custom(s); check(s,weather==4);
	s=make("JFW_Wind_Custom","1,2,3,0,9"); custom(s); check(s,weather==5);
	s=make("JFW_Precipitation_Custom","Snow,0.125,0,1,9"); custom(s); check(s,weather==6 && controls==3);

	static int scenes, animations;
	scenes=animations=0;
	commands.Set_Animation=[](GameObject *actor,const char *anim,bool loop,const char *part,float first,float last,bool blend){
		Require(actor==Handle(1) && !std::strcmp(anim,"run") && !part && first==2 && blend &&
			(loop?last==-1:last==7),anim,"animation settings");
		++animations;
	};
	s=make("JFW_Set_Animation_On_Custom","run,0,0,2,7,1,9"); custom(s);
	check(s,animations==1);
	s=make("JFW_Set_Model_Animation_On_Custom","run,0,0,2,7,1,runner,9"); custom(s);
	check(s,animations==2 && value=="runner");
	auto toggle="run,0,2,7,1,9,10";
	s=make("JFW_Enable_Disable_Animation_On_Custom",toggle);
	custom(s); resume(s,toggle); custom(s); check(s,animations==3);
	commands.Create_Object=[](const char *preset,const Vector3 &p){
		Require(!std::strcmp(preset,"Invisible_Object") && p.X==1 && p.Y==2 && p.Z==3,preset,"scene host");
		return Handle(7);
	};
	commands.Set_Facing=[](GameObject *host,float facing){
		Require(host==Handle(7) && facing==90,"scene","heading");
	};
	commands.Attach_Script=[](GameObject *host,const char *name,const char *args){
		Require(host==Handle(7) && !std::strcmp(name,"JFW_Cinematic") &&
			!std::strcmp(args,"scene.txt"),name,"control file");
		++scenes;
	};
	commands.Get_Random_Int=[](int lo,int hi){
		Require(lo==1 && hi==5,"scene","random selection");
		return 5;
	};
	s=make("JFW_Zone_Play_Cinematic","scene.txt,1 2 3,0,90");
	s->Entered(obj,Handle(3)); s->Entered(obj,other); check(s,scenes==1);
	s=make("JFW_Death_Play_Cinematic","scene.txt,1 2 3,90"); s->Killed(obj,other); check(s,scenes==2);
	s=make("JFW_Custom_Play_Cinematic","9,scene.txt,1 2 3,90"); custom(s); check(s,scenes==3);
	auto gate="10,9,0,0,0,0,0,0,scene.txt,1 2 3,90";
	s=make("JFW_Customs_Play_Cinematic",gate); custom(s); resume(s,gate); check(s,scenes==3);
	custom(s,10); custom(s,10); check(s,scenes==4);
	s=make("JFW_Looping_Cinematic","scene.txt,1 2 3,90,4,19"); check(s,scenes==5 && number==19);
	s->Timer_Expired(obj,19); check(s,scenes==6 && seconds==4);
	for(const char *name:{"JFW_Timer_Play_Cinematic","JFW_Timer_Play_Random_Cinematic",
			"JFW_Random_Timer_Play_Cinematic","JFW_Random_Timer_Play_Random_Cinematic"}) {
		std::string args=std::strstr(name,"Random_Timer")?"2,4,19,1,":"3,19,1,";
		if(std::strstr(name,"Play_Random")) args+="a,b,c,d,";
		args+="scene.txt,1 2 3,90";
		timers=scenes=0;
		s=make(name,args.c_str()); check(s,timers==1 && !scenes && seconds==3 && number==19);
		s->Timer_Expired(obj,18); s->Timer_Expired(obj,19); check(s,timers==2 && scenes==1);
	}

	Require(names.size()==78,"events","unique script coverage");
	Require(Set_Script_Commands(&original),"events","restore API");
	std::printf("script_autosave.tt_events=%zu PASS\n",names.size());
}
