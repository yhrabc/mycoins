#define WIN32_LEAN_AND_MEAN
#include<windows.h>
#include<algorithm>
#include<iostream>
#include<conio.h>
#include<fstream>
#include<sstream>
#include<vector>
#include<string>
#include<chrono>
#include<random>
#include<map>
#include<set>
#define kd(K) (GetAsyncKeyState(K)&0x8000)
using namespace std;
using namespace std::chrono;
const int scw=200,sch=100,block_type_count=10;
struct Position{
    int x,y;
    bool world;
};
struct Damageable{
    int hp,max_hp,last_hp;
    bool hit;
};
struct Entity:Position{};
struct Drop:Position{
    vector<pair<int,int>>block;
};
struct Mob:Entity,Damageable{
    int target_x,target_y;
    char name;
    bool can_shoot;
};
struct Bullet:Entity{
    int facing;
    string name;
};
struct Reward:Position{
    bool has_more;
    int score;
};
struct TextureAndColor{
    int block_color[block_type_count][2]={{7,7},{4,8},{6,6},{1,1},{1,12},{2,2},{14,14},{5,5},{3,3},{9,9}};
    int mob_color[2]={2,7};
    int bullet_color=6;
    int reward_color[2]={7,8};
    string mob_name_str="ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    string block_texture=" =*#+x$0*$";
    char drop_texture='@';
    int drop_color=11;
    char bullet_texture='-';
    char reward_texture='*';
    char boss_name='+';
}tex_color;
struct Game{
    int boss_idx=-1;
    int raw_dt[scw][sch][2];
    int total_tps,target_tps=10,tps;
    int can_summon_boss,plr_to_nw,reward_count,win;
    string name,seed;
    vector<Mob>mobs;
    vector<Drop>drops;
    vector<Bullet>bullets;
    vector<Reward>rewards;
}game;
struct Player:Entity,Damageable{
    int block[block_type_count];
    int jump_height,score,end_score,slot,place_x=20,place_y=10,mode;
    int attack_power=20,defense_power=100,defense_shop_buy_count,attack_shop_buy_count,bullet_count=0;
    bool is_jumping,is_fighting,facing,squat;
    string die;
}player;
map<string,int> zh_to_color={
    {"深蓝",1},
    {"深绿",2},
    {"深青",3},
    {"深红",4},
    {"深粉",5},
    {"深黄",6},
    {"深白",7},
    {"灰",8},
    {"蓝",9},
    {"绿",10},
    {"青",11},
    {"红",12},
    {"粉",13},
    {"黄",14},
    {"白",15}
};
map<int,string> color_to_zh;
struct BlockInfo{
    string name;
    int price;
};
map<pair<bool,int>,BlockInfo> block_info={
    {{0,0},{"空气",2}},
    {{0,1},{"地板",3}},
    {{0,2},{"金币",5}},
    {{0,3},{"梯子",6}},
    {{0,4},{"水",3}},
    {{0,5},{"地刺",4}},
    {{0,6},{"商店",5}},
    {{0,7},{"地狱传送门",1000}},
    {{0,8},{"最终金币",300}},
    {{0,9},{"武器商店",10}},
    {{1,0},{"空气",2}},
    {{1,1},{"地板",3}},
    {{1,2},{"金币",5}},
    {{1,3},{"梯子",6}},
    {{1,4},{"岩浆",3}},
    {{1,5},{"地刺",4}},
    {{1,6},{"商店",5}},
    {{1,7},{"主世界传送门",1000}},
    {{1,8},{"最终金币",300}},
    {{1,9},{"武器商店",10}},
};
map<string,int> gamerule={
    {"creative_mode",0},
    {"no_monster",0}
};
map<string,char> key_pos={
    {"jump",'W'},
    {"left",'A'},
    {"right",'D'},
    {"squat",'S'},
    {"dig_block",'E'},
    {"throw",'Q'},
    {"shop_buy",'R'},
    {"shop_sell",'G'},
    {"shoot",'F'},
    {"fight",'C'},
    {"cmd",'T'},
    {"speed_up",' '},
};
mt19937 gmob,gevent;
int getrand(mt19937&random,int a,int b){
    if(a>b)swap(a,b);
    return uniform_int_distribution<int>(a,b)(random);
}
string save_state(mt19937&random){
    ostringstream o;
    o<<random;
    string s=o.str();
    replace(s.begin(),s.end(),' ','_');
    return s;
}
bool use_state(mt19937&random,string s){
    replace(s.begin(),s.end(),'_',' ');
    istringstream i(s);
    return bool(i>>random);
}
inline long long get_ms(){
    return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
}
void sleep_ms(int m){
    long long start=get_ms();
    while(1){
        long long passed=get_ms()-start;
        if(passed>=m)break;
    }
}
int&dt(int x,int y,int world){
    static int _0_;
    _0_=0;
    if(x<0||x>=scw||y<0||y>=sch||world<0||world>=2)return _0_;
    return game.raw_dt[x][y][world];
}
size_t hash_str(string seed_text) {
    const size_t prime=0x100000001b3;
    size_t hash=0xcbf29ce484222325;
    for(char c:seed_text){
        hash^=(int)c;
        hash*=prime;
    }
    return hash;
}
bool save(string name){
    name+=".mycoinssave";
    ofstream fout(name);
    if(!fout)return 1;
    fout<<tex_color.bullet_texture<<' '<<tex_color.bullet_color<<' '<<tex_color.reward_texture<<' '<<player.mode<<' '<<game.win<<' '<<player.x<<' '<<player.world
    <<' '<<player.y<<' '<<player.jump_height<<' '<<player.score<<' '<<player.squat<<' '<<player.hp<<' '<<game.total_tps<<' '<<player.hit<<' '<<game.reward_count
    <<' '<<game.can_summon_boss<<' '<<game.plr_to_nw<<' '<<player.is_jumping<<' '<<player.is_fighting<<' '<<player.facing<<' '<<player.end_score<<' '<<player.slot
    <<' '<<player.place_y<<' '<<player.place_x<<' '<<game.boss_idx<<' '<<player.bullet_count<<' '<<player.last_hp<<' '<<player.max_hp<<' '<<tex_color.boss_name
    <<' '<<tex_color.drop_color<<' '<<tex_color.drop_texture<<' '<<game.target_tps<<'\n';
    fout<<player.die<<'\n';
    fout<<game.seed<<'\n';
    fout<<tex_color.block_texture<<'\n';
    fout<<tex_color.mob_name_str<<'\n';
    for(int i=0;i<block_type_count;i++)fout<<player.block[i]<<' ';
    fout<<'\n';
    for(int i=0;i<2;i++)fout<<tex_color.reward_color[i]<<' ';
    fout<<'\n';
    for(int i=0;i<block_type_count;i++)fout<<tex_color.block_color[i][0]<<' ';
    fout<<'\n';
    for(int i=0;i<block_type_count;i++)fout<<tex_color.block_color[i][1]<<' ';
    fout<<'\n';
    for(int i=0;i<2;i++)fout<<tex_color.mob_color[i]<<' ';
    fout<<'\n';
    for(int i=0;i<sch;i++){
        for(int j=0;j<scw;j++)fout<<dt(j,i,0)<<' ';
        fout<<'\n';
    }
    for(int i=0;i<sch;i++){
        for(int j=0;j<scw;j++)fout<<dt(j,i,1)<<' ';
        fout<<'\n';
    }
    fout<<game.mobs.size()<<'\n';
    for(auto&x:game.mobs)fout<<x.x<<' '<<x.y<<' '<<x.hp<<' '<<x.name<<' '<<x.can_shoot<<' '<<x.target_x<<' '<<x.target_y<<' '<<x.last_hp<<' '<<x.hit<<' '<<x.max_hp<<' '<<x.world<<'\n';
    fout<<game.rewards.size()<<'\n';
    for(auto&x:game.rewards)fout<<x.score<<' '<<x.x<<' '<<x.y<<' '<<x.world<<' '<<x.has_more<<'\n';
    fout<<game.bullets.size()<<'\n';
    for(auto&x:game.bullets)fout<<x.x<<' '<<x.y<<' '<<x.facing<<' '<<x.name<<' '<<x.world<<'\n';
    fout<<gamerule.size()<<'\n';
    for(auto&i:gamerule)fout<<i.first<<' '<<i.second<<'\n';
    fout<<key_pos.size()<<'\n';
    for(auto&i:key_pos)fout<<i.first<<' '<<'\''<<i.second<<'\''<<'\n';
    fout<<game.drops.size()<<'\n';
    for(auto&drop:game.drops){
        fout<<drop.x<<' '<<drop.y<<' '<<drop.world<<'\n';
        fout<<drop.block.size()<<'\n';
        for(auto&x:drop.block)fout<<x.first<<' '<<x.second<<'\n';
    }
    fout<<player.attack_power<<'\n';
    fout<<player.attack_shop_buy_count<<'\n';
    fout<<player.defense_power<<'\n';
    fout<<player.defense_shop_buy_count<<'\n';
    fout<<save_state(gmob)<<'\n'<<save_state(gevent)<<'\n';
    fout.close();
    return 0;
}
int __stdcall auto_close(DWORD type){
    if(type==CTRL_CLOSE_EVENT)if(!game.name.empty())save(game.name);
    return 1;
}
bool load(string name){
    name+=".mycoinssave";
    ifstream fin(name);
    if(!fin)return 1;
    fin>>tex_color.bullet_texture>>tex_color.bullet_color>>tex_color.reward_texture>>player.mode>>game.win>>player.x>>player.world>>player.y>>player.jump_height>>
    player.score>>player.squat>>player.hp>>game.total_tps>>player.hit>>game.reward_count>>game.can_summon_boss>>game.plr_to_nw>>player.is_jumping>>player.is_fighting>>
    player.facing>>player.end_score>>player.slot>>player.place_y>>player.place_x>>game.boss_idx>>player.bullet_count>>player.last_hp>>player.max_hp>>tex_color.boss_name
    >>tex_color.drop_color>>tex_color.drop_texture>>game.target_tps;
    getline(fin,player.die);
    getline(fin,player.die);
    getline(fin,game.seed);
    getline(fin,tex_color.block_texture);
    getline(fin,tex_color.mob_name_str);
    for(int i=0;i<block_type_count;i++)fin>>player.block[i];
    for(int i=0;i<2;i++)fin>>tex_color.reward_color[i];
    for(int i=0;i<block_type_count;i++)fin>>tex_color.block_color[i][0];
    for(int i=0;i<block_type_count;i++)fin>>tex_color.block_color[i][1];
    for(int i=0;i<2;i++)fin>>tex_color.mob_color[i];
    for(int i=0;i<sch;i++)for(int j=0;j<scw;j++)fin>>dt(j,i,0);
    for(int i=0;i<sch;i++)for(int j=0;j<scw;j++)fin>>dt(j,i,1);
    int size;
    fin>>size;
    game.mobs.resize(size);
    for(auto&x:game.mobs)fin>>x.x>>x.y>>x.hp>>x.name>>x.can_shoot>>x.target_x>>x.target_y>>x.last_hp>>x.hit>>x.max_hp>>x.world;
    fin>>size;
    game.rewards.resize(size);
    for(auto&x:game.rewards)fin>>x.score>>x.x>>x.y>>x.world>>x.has_more;
    fin>>size;
    game.bullets.resize(size);
    for(auto&x:game.bullets)fin>>x.x>>x.y>>x.facing>>x.name>>x.world;
    gamerule.clear();
    fin>>size;
    for(int i=0;i<size;i++){
        string rule_name;
        int rule_val;
        fin>>rule_name>>rule_val;
        gamerule[rule_name]=rule_val;
    }
    key_pos.clear();
    fin>>size;
    for(int i=0;i<size;i++){
        string name;
        string key(4,'\0');
        fin>>name;
        fin.read(&key[0],4);
        key_pos[name]=key[2];
    }
    game.drops.clear();
    fin>>size;
    game.drops.resize(size);
    for(auto&drop:game.drops){
        fin>>drop.x>>drop.y>>drop.world;
        fin>>size;
        drop.block.resize(size);
        for(auto&x:drop.block)fin>>x.first>>x.second;
    }
    fin>>player.attack_power;
    fin>>player.attack_shop_buy_count;
    fin>>player.defense_power;
    fin>>player.defense_shop_buy_count;
    string state;
    fin>>state;if(!use_state(gmob,state))gmob.seed((unsigned)hash_str(game.seed+"mob"));
    fin>>state;if(!use_state(gevent,state))gevent.seed((unsigned)hash_str(game.seed+"event"));
    fin.close();
    return 0;
}
string pad_line(string line){
    int len=0;
    for(size_t i=0;i<line.size();i++){
        unsigned char c=line[i];
        if(c<0x80){
            len++;
        }else if((c&0xE0)==0xC0){
            len+=2;
            i+=1;
        }else if((c&0xF0)==0xE0){
            len+=2;
            i+=2;
        }else if((c&0xF8)==0xF0){
            len+=2;
            i+=3;
        }
    }
    return string(max(0,40-len),' ')+"\n";
}
void enable_ansi(){
    HANDLE hConsole=GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode=0;
    GetConsoleMode(hConsole,&mode);
    mode|=0x0004;
    SetConsoleMode(hConsole,mode);
}
string get_color(int type,int use_bg_color=0,bool highlight=0,bool needstring=0){
    string ansi="";
    int colors[]={34,32,36,31,35,33,37,90,94,92,96,91,95,93,97};
    if(type>0&&type<=15){
        ansi="\033["+to_string(colors[type-1])+";40m";
        if(use_bg_color){
            if(highlight){
                ansi="\033["+to_string(colors[type-1])+";10"+to_string(player.world)+"m";
            }else{
                ansi="\033["+to_string(colors[type-1])+";4"+to_string(player.world)+"m";
            }
        }
    }else ansi="\033[0;40m";
    if(needstring){
        return ansi;
    }else{
        cout<<ansi;
        return "";
    }
    /*  1    深蓝色
        2    深绿色
        3    深青色
        4    深红色
        5    深粉色
        6    黄色
        7    深白色
        8    灰色
        9    浅蓝色
        10  浅绿色
        11  浅青色
        12  浅红色
        13  浅粉色
        14  浅黄色
        15  浅白色
    */
}
inline void clear(bool only_move_cursor=0){
    if(only_move_cursor)cout<<"\033[1;1H";
    else{
        system("cls");
    }
}
void hide_cursor(){
    cout<<"\033[?25l";
}
void show_cursor(){
    cout<<"\033[?25h";
}
void slowly_type(string text,int speed){
    for(auto&c:text){
        cout<<c;
        sleep_ms(speed);
    }
    sleep_ms(speed);
    cout<<'\n';
}
void randd(){
    mt19937 gworld((unsigned)hash_str(game.seed+"world"));
    game.mobs.resize(20);
    for(int ii=0;ii<2;ii++){
        for(int j=0;j<scw;j++){
            dt(j,0,ii)=1;
            dt(j,sch-1,ii)=1;
        }
        for(int i=1;i<sch-1;i++){
            for(int j=0;j<scw;j++){
                dt(j,i,ii)=0;
            }
        }
        int space;
        for(int i=0;i<2;i++){
            space=getrand(gworld,2,3);
            for(int j=1;j<sch-1;j+=space){
                int start=getrand(gworld,0,scw-1);
                int len=getrand(gworld,15,39);
                int end=start+len;
                if(end>=scw)end=scw-1;
                for(int k=start;k<=end;k++)dt(k,j,ii)=1;
                if(j+1<sch-1){
                    int start=end+getrand(gworld,10,24);
                    if(start>=scw)start=scw-30;
                    int len=getrand(gworld,8,27);
                    int end=start+len;
                    if(end>=scw)end=scw-1;
                    for(int k=start;k<=end;k++)dt(k,j+1,ii)=1;
                }
            }
        }
        int platform_count=getrand(gworld,40,71);
        for(int k=0;k<platform_count;k++){
            int yy=getrand(gworld,0,(sch-20)-1)+10;
            int xx=getrand(gworld,0,scw-1);
            int len=getrand(gworld,5,24);
            int empty=1;
            for(int j=xx;j<xx+len&&j<scw;j++){
                if(dt(j,yy,ii)){
                    empty=0;
                    break;
                }
            }
            if(empty)for(int j=xx;j<xx+len&&j<scw;j++)dt(j,yy,ii)=1;
        }
        vector<int>type={2,4,5,6,8,9};
        vector<pair<int,int>>spawn_cnt={{200,400},{15,9},{15,24},{9,9},{50,50},{9,9}};
        vector<bool>on_floor={1,0,1,1,1,1};
        vector<bool>in_nw={0,0,0,0,1,0};
        int xx,yy;
        for(size_t k=0;k<type.size();k++){
            if(!in_nw[k]||(in_nw[k]&&ii)){
                int count=(getrand(gworld,0,spawn_cnt[k].first-1))+spawn_cnt[k].second;
                for(int j=0;j<count;j++){
                    do{
                        yy=getrand(gworld,0,sch-1);
                        xx=getrand(gworld,0,scw-1);
                    }while(dt(xx,yy,ii)||(dt(xx,yy+1,ii)!=1&&on_floor[k]));
                    dt(xx,yy,ii)=type[k];
                }
            }
        }
    }
    player.x=getrand(gworld,0,scw-1);
    player.y=getrand(gworld,0,sch-1);
    while(dt(player.x,player.y,player.world)!=0||dt(player.x,player.y+1,player.world)!=1){
        player.x=getrand(gworld,0,scw-1);
        player.y=getrand(gworld,0,sch-1);
    }
    for(auto&mob:game.mobs)mob.x=getrand(gworld,0,scw-1),mob.target_x=mob.x;
    for(auto&mob:game.mobs)mob.y=getrand(gworld,0,sch-1),mob.target_y=mob.y;
    for(auto&mob:game.mobs)mob.max_hp=mob.hp=100,mob.name=tex_color.mob_name_str[getrand(gworld,0,tex_color.mob_name_str.size()-1)],mob.can_shoot=!(getrand(gworld,0,4));
    for(size_t i=0;i<game.mobs.size()/2;i++)game.mobs[i].world=0;
    for(size_t i=game.mobs.size()/2;i<game.mobs.size();i++)game.mobs[i].world=1;
    game.reward_count=getrand(gworld,15,19);
    game.rewards.resize(game.reward_count);
    for(auto&i:game.rewards)i.world=1;
    game.reward_count+=getrand(gworld,15,19);
    game.rewards.resize(game.reward_count);
    for(auto&i:game.rewards)i.has_more=!(getrand(gworld,0,9));
    for(int i=0;i<game.reward_count;i++){
        game.rewards[i].score=getrand(gworld,50,149);
        int yy,xx;
        do{
            yy=getrand(gworld,0,sch-1);
            xx=getrand(gworld,0,scw-1);
        }while(!(dt(xx,yy,game.rewards[i].world)==0&&dt(xx,yy+1,game.rewards[i].world)==1));
        game.rewards[i].x=xx;
        game.rewards[i].y=yy;
        dt(xx,yy,game.rewards[i].world)=2;
    }
    player.max_hp=player.hp=100;
}
bool hasone(){
    for(int i=1;i<sch;i++){
        for(int j=0;j<scw;j++){
            if(dt(j,i-1,player.world)==0&&dt(j,i,player.world)==1)return 1;
        }
    }
    return 0;
}
void check_coin(){
    if(dt(player.x,player.y,player.world)==2){
        dt(player.x,player.y,player.world)=0;
        player.score++;
        player.hp+=5;
        int xx=(getrand(gevent,0,(scw-2)-1))+1,yy=(getrand(gevent,0,(sch-2)-1))+1;
        if(hasone()){
            while(dt(xx,yy,player.world)!=0||dt(xx,yy+1,player.world)!=1){
                xx=(getrand(gevent,0,(scw-2)-1))+1;
                yy=(getrand(gevent,0,(sch-2)-1))+1;
            }
        }
        dt(xx,yy,player.world)=2;
    }
    if(dt(player.x,player.y,player.world)==8&&player.world==1){
        dt(player.x,player.y,player.world)=0;
        player.end_score++;
        player.score+=250;
        player.hp+=5;
        int xx=(getrand(gevent,0,(scw-2)-1))+1,yy=(getrand(gevent,0,(sch-2)-1))+1;
        if(hasone()){
            while(dt(xx,yy,player.world)!=0||dt(xx,yy+1,player.world)!=1){
                xx=(getrand(gevent,0,(scw-2)-1))+1;
                yy=(getrand(gevent,0,(sch-2)-1))+1;
            }
        }
        dt(xx,yy,player.world)=8;
    }
    for(int i=0;i<game.reward_count;i++){
        if(game.rewards[i].x==player.x&&game.rewards[i].y==player.y&&player.world==game.rewards[i].world){
            game.rewards[i].x=-30;
            game.rewards[i].y=-30;
            player.score+=game.rewards[i].score*(game.rewards[i].has_more*4+1);
            game.rewards[i].score=getrand(gevent,50,149);
            int xx=(getrand(gevent,0,(scw-2)-1))+1,yy=(getrand(gevent,0,(sch-2)-1))+1;
            if(hasone()){
                while(dt(xx,yy,player.world)!=0||dt(xx,yy+1,player.world)!=1){
                    xx=(getrand(gevent,0,(scw-2)-1))+1;
                    yy=(getrand(gevent,0,(sch-2)-1))+1;
                }
            }
            game.rewards[i].x=xx;
            game.rewards[i].y=yy;
            dt(xx,yy,player.world)=2;
            break;
        }
    }
}
void print(){
    string out;
    ostringstream final_out;
    int pos=0;
    int view[20][40];
    int color[5000]={};
    auto add_color=[&color](string out,int colour,int&pos){
        string padded;
        out+=pad_line(out);
        padded+=out;
        for(size_t i=0;i<out.size();i++)color[pos++]=colour;
        return padded;
    };
    int screen_x=player.x-20,screen_y=player.y-10;
    for(int i=0;i<20;i++){
        for(int j=0;j<40;j++){
            if(screen_y+i>=0&&screen_y+i<sch&&screen_x+j>=0&&screen_x+j<scw)view[i][j]=dt(screen_x+j,screen_y+i,player.world);
            else view[i][j]=0;
        }
    }
    for(int i=0;i<20;i++){
        for(int j=0;j<40;j++){
            bool find_drop=0;
            Drop temp_drop;
            for(auto&drop:game.drops){
                if(j==drop.x-screen_x&&i==drop.y-screen_y&&drop.world==player.world){
                    find_drop=1;
                    temp_drop=drop;
                    break;
                }
            }
            bool find_mob=0;
            Mob temp_mob;
            for(auto&mob:game.mobs){
                if(j==mob.x-screen_x&&i==mob.y-screen_y&&mob.hp>0&&mob.world==player.world){
                    find_mob=1;
                    temp_mob=mob;
                    break;
                }
            }
            Reward temp_reward;
            bool find_reward=0;
            for(auto&reward:game.rewards){
                if(j==reward.x-screen_x&&i==reward.y-screen_y&&player.world==reward.world){
                    find_reward=1;
                    temp_reward=reward;
                    break;
                }
            }
            bool find_bullet=0;
            for(auto&bullet:game.bullets){
                if(j==bullet.x-screen_x&&i==bullet.y-screen_y&&bullet.world==player.world){
                    find_bullet=1;
                    break;
                }
            }
            if(j==20&&i==10){
                out+=player.squat?'_':'|';
                color[pos++]=(!player.hit?1:12);
            }else if(find_mob&&!gamerule["no_monster"]){
                out+=temp_mob.name;
                color[pos++]=(!temp_mob.hit?tex_color.mob_color[temp_mob.can_shoot]:12);
            }else if(j==21&&i==10&&player.is_fighting&&player.facing){
                out+='>';
                color[pos++]=12;
            }else if(j==19&&i==10&&player.is_fighting&&!player.facing){
                out+='<';
                color[pos++]=12;
            }else if(find_bullet){
                out+=tex_color.bullet_texture;
                color[pos++]=tex_color.bullet_color;
            }else if(find_reward){
                out+=tex_color.reward_texture;
                if(temp_reward.has_more)color[pos++]=tex_color.reward_color[(game.total_tps/10)%2];
                else color[pos++]=tex_color.reward_color[0];
            }else if(find_drop){
                out+=tex_color.drop_texture;
                color[pos++]=tex_color.drop_color;
            }else{
                out+=tex_color.block_texture[view[i][j]];
                color[pos++]=tex_color.block_color[view[i][j]][player.world];
            }
        }
        out+='\n';
        color[pos++]=7;
    }
    out+=add_color("金币:"+to_string(player.score),2,pos);
    out+=add_color("最终金币:"+to_string(player.end_score),2,pos);
    out+=add_color("血量:"+string(min(10,max(player.hp/10,0)),'=')+string(10-(min(10,max(player.hp/10,0))),'-'),4,pos);
    out+=add_color("刻率:"+to_string(game.tps),4,pos);
    out+=add_color("物资["+to_string(player.slot)+"]:("+block_info[{player.world,player.slot}].name+')'+to_string(player.block[player.slot]),4,pos);
    out+=add_color("子弹量:"+to_string(player.bullet_count),4,pos);
    out+=add_color("坐标  x:"+to_string(player.x)+"  y:"+to_string(player.y),4,pos);
    out.pop_back(); 
    string last_color="";
    for(int i=0;i<820;i++){
        string this_color=get_color(color[i],1,i==player.place_y*41+player.place_x,1);
        if(this_color!=last_color)final_out<<this_color,last_color=this_color;
        final_out<<out[i];
    }
    last_color="";
    for(size_t i=820;i<out.size();i++){
        string this_color=get_color(color[i],0,0,1);
        unsigned char c=out[i];
        if(this_color!=last_color)final_out<<this_color,last_color=this_color;
        if(c<0x80){
            final_out<<out[i];
        }else if((c&0xE0)==0xC0){
            final_out<<out[i]<<out[i+1];
            i+=1;
        }else if((c&0xF0)==0xE0){
            final_out<<out[i]<<out[i+1]<<out[i+2];
            i+=2;
        }else if((c&0xF8)==0xF0){
            final_out<<out[i]<<out[i+1]<<out[i+2]<<out[i+3];
            i+=3;
        }
    }
    clear(1);
    cout<<final_out.str();
    cout.flush();
}
void init_game(){
    enable_ansi();
    hide_cursor();
    SetConsoleCtrlHandler(auto_close,1);
    system("chcp 65001 > nul");
    system("mode con cols=40 lines=27");
    for(auto&i:zh_to_color)color_to_zh[i.second]=i.first;
    cout<<"欢迎来到Mycoins\n";
    cout<<"选择：\n";
    cout<<"1.创建游戏\n";
    cout<<"2.读取存档\n";
    int choose;
    choose=_getch()-'0';
    while(choose!=1&&choose!=2){
        clear();
        cout<<"请按1或2";
        sleep_ms(1000);
        clear();
        cout<<"欢迎来到Mycoins\n";
        cout<<"选择：\n";
        cout<<"1.创建游戏\n";
        cout<<"2.读取存档\n";
        choose=_getch()-'0';
    }
    if(choose==1){
        show_cursor();
        cout<<"请输入世界名称：";
        getline(cin,game.name);
        cout<<"输入种子(留空以随机生成种子):";
        getline(cin,game.seed);
        if(game.seed==""){
            string chars={"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"};
            uint64_t time=high_resolution_clock::now().time_since_epoch().count();
            mt19937 gseed((uint32_t)(((time^time>>33)*0xff51afd7ed558ccd)>>32));
            game.seed.resize(getrand(gseed,10,19));
            for(auto&i:game.seed)i=chars[getrand(gseed,0,chars.size()-1)];
        }
        gmob.seed((uint32_t)hash_str(game.seed+"mob"));
        gevent.seed((uint32_t)hash_str(game.seed+"event"));
        hide_cursor();
        clear();
        cout<<R"(请输入游戏模式：
1.生存/创造模式
2.极限模式
)";
        player.mode=_getch()-'0';
        while(player.mode!=1&&player.mode!=2){
            clear();
            cout<<"请按1或2\n";
            sleep_ms(1000);
            clear();
            cout<<R"(请输入游戏模式：
1.生存/创造模式
2.极限模式
            )";
            player.mode=_getch()-'0';
        }
        randd();
        save(game.name);
    }else if(choose==2){
        show_cursor();
        cout<<"请输入世界名称：";
        getline(cin,game.name);
        hide_cursor();
        if(load(game.name)){
            clear();
            cout<<"文件不存在或已被占用";
            sleep_ms(1000);
            exit(0);
        }
    }
}
void settings(){
    while(_kbhit())_getch();
    while(1){
        clear();
        cout<<"设置:\n";
        cout<<"1.刻率设置\n";
        cout<<"2.材质包加载\n";
        cout<<"3.查看材质包制作方式\n";
        cout<<"4.当前材质包\n";
        cout<<"5.按键设置\n";
        cout<<"6.退出\n";
        char choose=_getch()-'0';
        if(choose==1){
            clear();
            show_cursor();
            while(_kbhit())_getch();
            cout<<"请输入最大刻率:";
            int new_tps;
            cin>>new_tps;
            hide_cursor();
            if(cin.fail()){
                clear();
                cout<<"输入无效！\n";
                sleep_ms(1000);
            }else if(new_tps>1000||new_tps<=0){
                clear();
                cout<<"刻率在1~1000之间(包括)\n";
                sleep_ms(1000);
            }else game.target_tps=new_tps;
            cin.clear();
            cin.ignore(INT_MAX,'\n');
        }else if(choose==2){
            while(_kbhit())_getch();
            clear();
            show_cursor();
            cout<<"输入材质包路径：";
            string path;
            getline(cin,path);
            hide_cursor();
            ifstream fin(path);
            if(fin){
                string token;
                int cnt=0;
                bool wrong=0;
                auto has_wrong=[&wrong](){clear();cout<<"材质包格式错误";sleep_ms(1000);clear();wrong=1;};
                while(fin>>token)cnt++;
                if(cnt==12+block_type_count*2){
                    fin.clear();
                    fin.seekg(0);
                    getline(fin,tex_color.block_texture);
                    if(tex_color.block_texture.size()!=block_type_count){
                        has_wrong();
                        continue;
                    }
                    string in_color;
                    for(int i=0;i<=1;i++){
                        for(int j=0;j<block_type_count;j++){
                            fin>>in_color;
                            if(!zh_to_color.count(in_color)){
                                has_wrong();
                                break;
                            }
                            tex_color.block_color[j][i]=zh_to_color[in_color];
                        }
                        if(wrong)break;
                    }
                    if(wrong)continue;
                    string new_mob_name_str;
                    getline(fin,new_mob_name_str);
                    getline(fin,new_mob_name_str);
                    if(new_mob_name_str.size()){
                        tex_color.mob_name_str=new_mob_name_str;
                        for(auto&mob:game.mobs)mob.name=tex_color.mob_name_str[(game.total_tps+mob.x*mob.target_y)%tex_color.mob_name_str.size()];
                    }else{
                        has_wrong();
                        continue;
                    }
                    fin>>tex_color.boss_name;
                    if(game.boss_idx!=-1)game.mobs[game.boss_idx].name=tex_color.boss_name;
                    for(int i=0;i<2;i++){
                        fin>>in_color;
                        if(!zh_to_color.count(in_color)){
                            has_wrong();
                            break;
                        }
                        tex_color.mob_color[i]=zh_to_color[in_color];
                    }
                    if(wrong)continue;
                    fin>>tex_color.bullet_texture>>in_color;
                    if(!zh_to_color.count(in_color))has_wrong();
                    if(wrong)continue;
                    tex_color.bullet_color=zh_to_color[in_color];
                    fin>>tex_color.drop_texture>>in_color;
                    if(!zh_to_color.count(in_color))has_wrong();
                    if(wrong)continue;
                    tex_color.drop_color=zh_to_color[in_color];
                    fin>>tex_color.reward_texture;
                    for(int i=0;i<2;i++){
                        fin>>in_color;
                        if(!zh_to_color.count(in_color)){
                            has_wrong();
                            break;
                        }
                        tex_color.reward_color[i]=zh_to_color[in_color];
                    }
                    if(wrong)continue;
                    fin.close();
                }else{
                    clear();
                    cout<<"材质包格式错误";
                    sleep_ms(1000);
                    clear();
                    continue;
                }
            }else{
                clear();
                cout<<"材质包文件不存在或被占用";
                sleep_ms(1000);
                clear();
            }
        }else if(choose==3){
            clear();
            cout<<"制作方式：\n";
            cout<<"每个方块的贴图（"+to_string(block_type_count)+"个字符的字符串）\n";
            cout<<"主世界方块的颜色"+to_string(block_type_count)+"个\n";
            cout<<"地狱方块的颜色"+to_string(block_type_count)+"个\n";
            cout<<"怪物贴图(可见字符组成的字符串)\n";
            cout<<"boss贴图(可见字符)\n";
            cout<<"正常怪物的颜色 能发射子弹的怪物的颜色\n";
            cout<<"子弹的贴图 子弹的颜色\n";
            cout<<"掉落物的贴图 掉落物的颜色\n";
            cout<<"非正常金币的贴图\n";
            cout<<"正常的给予金币的金币的颜色\n";
            cout<<"隐藏的给予金币的金币的颜色\n";
            cout<<"所有颜色：";
            int cnt=0;
            for(auto&i:zh_to_color)cout<<(cnt?"、":"")<<i.first,cnt++;
            _getch();
        }else if(choose==4){
            clear();
            cout<<tex_color.block_texture<<'\n';
            for(int i=0;i<block_type_count;i++)cout<<color_to_zh[tex_color.block_color[i][0]]<<' ';
            cout<<'\n';
            for(int i=0;i<block_type_count;i++)cout<<color_to_zh[tex_color.block_color[i][1]]<<' ';
            cout<<'\n'<<tex_color.mob_name_str<<'\n'<<tex_color.boss_name<<'\n'<<color_to_zh[tex_color.mob_color[0]]<<' '<<color_to_zh[tex_color.mob_color[1]]<<'\n';
            cout<<tex_color.bullet_texture<<' '<<color_to_zh[tex_color.bullet_color]<<'\n';
            cout<<tex_color.drop_texture<<' '<<color_to_zh[tex_color.drop_color]<<'\n';
            cout<<tex_color.reward_texture<<'\n';
            for(int i=0;i<2;i++)cout<<color_to_zh[tex_color.reward_color[i]]<<'\n';
            _getch();
        }else if(choose==5){
            while(_kbhit())_getch();
            show_cursor();
            clear();
            cout<<R"(固定键位：
esc:从游戏退出到设置界面
方向键:更改放方块的位置
数字键:放置物品
小键盘数字键:切换物品栏预览
)";
            string out="非固定键位：\n";
            for(auto&i:key_pos)out+=i.first+":'"+string(1,i.second)+"'\n";
            cout<<out;
            cout<<"输入新键位(按上面顺序输入,必须为可见字符(包括空格):";
            string key;
            bool wrong=0;
            auto has_wrong=[&wrong](string str){clear();cout<<str;sleep_ms(1000);clear();wrong=1;};
            getline(cin,key);
            hide_cursor();
            for(auto&c:key)c=((c>='a'&&c<='z')?c-32:c);
            for(auto&c:key){
                if(c>='0'&&c<='9'){
                    has_wrong("不能和固定键位冲突");
                    break;
                }
            }
            set<char> s;
            for(auto&c:key)s.insert(c);
            if(s.size()!=key.size())has_wrong("不能包含重复按键");
            if(key.size()!=key_pos.size())has_wrong("长度不正确");
            if(wrong)continue;
            int cnt=0;
            for(auto&i:key_pos)i.second=key[cnt],cnt++;
            hide_cursor();
        }else if(choose==6){
            break;
        }else{
            clear();
            cout<<"请按1、2、3、4、5或6\n";
            sleep_ms(1000);
        }
    }
}
bool move(){
    if(gamerule["creative_mode"])player.hit=0,player.hp=player.max_hp;
    game.total_tps++;
    if(!(game.total_tps%(10*game.target_tps)))save(game.name);
    for(int i=99;i>=0;i--){
        for(int j=scw-1;j>=0;j--){
            if(dt(j,i,player.world)==4){
                if(dt(j,i+1,player.world)!=0&&dt(j,i+1,player.world)!=4){
                    if(dt(j-1,i,player.world)!=4&&dt(j-1,i,player.world)==0)dt(j-1,i,player.world)=4,j--;
                    if(dt(j+1,i,player.world)!=4&&dt(j+1,i,player.world)==0)dt(j+1,i,player.world)=4;
                }else if(dt(j,i+1,player.world)!=4&&dt(j,i+1,player.world)==0)dt(j,i+1,player.world)=4;
            }
        }
    }
    if(player.score>1000&&!game.plr_to_nw){
        if(player.x!=scw-1)dt(player.x+1,player.y,player.world)=7,game.plr_to_nw=1;
        else dt(player.x-1,player.y,player.world)=7,game.plr_to_nw=1;
    }
    if(dt(player.x,player.y,player.world)==7&&player.x>=0&&player.y>=0&&player.x<scw&&player.y<sch){
        if(player.world==0)player.world=1;
        else player.world=0;
        dt(player.x,player.y,!player.world)=0;
        if(player.x!=scw-1)dt(player.x+1,player.y,player.world)=7;
        else dt(player.x-1,player.y,player.world)=7;
    }
    if(player.end_score>=20&&!game.can_summon_boss){
        Mob a={};
        a.hp=1000;
        a.x=player.x;
        a.y=player.y;
        a.name=tex_color.boss_name;
        a.can_shoot=1;
        a.max_hp=1000;
        a.world=1;
        game.boss_idx=game.mobs.size();
        game.mobs.push_back(a);
        game.can_summon_boss=1;
    }
    if(game.boss_idx!=-1&&game.mobs[game.boss_idx].hp<=0&&!game.win){
        dt(game.mobs[game.boss_idx].x,game.mobs[game.boss_idx].y,game.mobs[game.boss_idx].world)=7;
        game.mobs.erase(game.mobs.begin()+game.boss_idx);
        game.boss_idx=-1;
        clear();
        cout<<"          你通关了 Mycoins\n       版本:1.6.5   作者:123";
        game.win=1;
        sleep_ms(4000);
    }
    for(size_t i=0;i<game.mobs.size();i++){
        auto& mob=game.mobs[i];
        if(mob.world==player.world){
            if(player.facing==0&&mob.x==player.x-1&&mob.y==player.y&&player.is_fighting&&!gamerule["no_monster"]&&mob.hp>0)mob.hp-=player.attack_power;
            if(player.facing==1&&mob.x==player.x+1&&mob.y==player.y&&player.is_fighting&&!gamerule["no_monster"]&&mob.hp>0)mob.hp-=player.attack_power;
            if(mob.hp<=0&&!gamerule["no_monster"]&&i!=(size_t)game.boss_idx)mob.y=getrand(gmob,0,sch-1),mob.x=getrand(gmob,0,scw-1),mob.hp=mob.max_hp;
            if(!(game.total_tps%5)&&!gamerule["no_monster"]&&mob.hp<mob.max_hp)mob.hp++;
            if(mob.x==mob.target_x&&mob.y==mob.target_y&&!gamerule["no_monster"]){
                int xx=mob.x+((getrand(gmob,0,20))-10),yy=mob.y+((getrand(gmob,0,20))-10);
                int ma=1000;
                while((dt(xx,yy,mob.world)==6||dt(xx,yy,mob.world)==9)&&ma--)xx=mob.x+((getrand(gmob,0,20))-10),yy=mob.y+((getrand(gmob,0,20))-10);
                mob.target_x=xx;
                mob.target_y=yy;
            }
            if(((abs(player.x-mob.x)<=10&&abs(player.y-mob.y)<=10)||i==(size_t)game.boss_idx)&&!gamerule["creative_mode"]&&dt(player.x,player.y,mob.world)!=6&&dt(player.x,player.y,mob.world)!=9)mob.target_x=player.x,mob.target_y=player.y;
            if(mob.target_x<=0)mob.target_x=0;
            if(mob.target_x>=scw)mob.target_x=scw-1;
            if(mob.target_y<=0)mob.target_y=0;
            if(mob.target_y>=sch)mob.target_y=sch-1;
            if(game.total_tps%2&&!gamerule["no_monster"]&&mob.hp>0){
                if(mob.x<mob.target_x&&abs(mob.x-mob.target_x)>=abs(mob.y-mob.target_y))mob.x++;
                if(mob.x>mob.target_x&&abs(mob.x-mob.target_x)>=abs(mob.y-mob.target_y))mob.x--;
                if(mob.y<mob.target_y&&abs(mob.y-mob.target_y)>=abs(mob.x-mob.target_x))mob.y++;
                if(mob.y>mob.target_y&&abs(mob.y-mob.target_y)>=abs(mob.x-mob.target_x))mob.y--;
            }
            if(dt(mob.x,mob.y,mob.world)==5&&!gamerule["no_monster"]&&mob.hp>0)mob.hp-=10;
            if(dt(mob.x,mob.y,mob.world)==4&&mob.world==1&&!gamerule["no_monster"]&&mob.hp>0)mob.hp-=5;
            if(dt(mob.x,mob.y,mob.world)==4&&mob.world==0&&!gamerule["no_monster"]&&mob.hp>0)mob.hp-=2;
            if(mob.can_shoot&&!(game.total_tps%10)&&getrand(gmob,0,1)&&!gamerule["no_monster"]&&mob.hp>0)game.bullets.push_back({mob.x,mob.y,mob.world,mob.x<player.x,string(1,mob.name)});
        }
    }
    for(size_t i=0;i<game.drops.size();i++){
        auto&drop=game.drops[i];
        if(drop.x==player.x&&drop.y==player.y&&drop.world==player.world){
            for(auto i:drop.block)player.block[i.first]+=i.second;
            game.drops.erase(game.drops.begin()+i);
            break;
        }
    }
    for(auto&drop:game.drops){
        if(dt(drop.x,drop.y,drop.world)==1)drop.y--;
        else if(dt(drop.x,drop.y,drop.world)==0&&dt(drop.x,drop.y+1,drop.world)==0)drop.y++;
    }
    for(size_t i=0;i<game.drops.size();i++)if(game.drops[i].y>140)game.drops.erase(game.drops.begin()+i),i--;
    if(game.total_tps%2)player.hp++;
    if(player.hp>=player.max_hp)player.hp=player.max_hp;
    if(!(game.total_tps%4)&&dt(player.x,player.y,player.world)==4&&player.world==0)player.hp-=3,player.die="你在水里窒息而亡";
    if(dt(player.x,player.y,player.world)==4&&player.world==1)player.hp-=5,player.die="你试图在岩浆里游泳";
    if(dt(player.x,player.y,player.world)==5)player.hp-=10,player.die="你被地刺扎死了";
    for(auto&mob:game.mobs)if(player.x==mob.x&&player.y==mob.y&&!gamerule["creative_mode"]&&!gamerule["no_monster"]&&mob.hp>0&&mob.world==player.world)player.hp-=(5>>player.squat),player.die="你被"+string(1,mob.name)+"杀死了";
    if(player.y>120)player.hp-=5+player.y-120,player.die="你掉入了虚空";
    for(auto&bullet:game.bullets)if(bullet.x>-30&&bullet.x<230&&bullet.world==player.world)bullet.x+=(bullet.facing?1:-1);
    for(size_t i=0;i<game.bullets.size();i++){
        bool ok=0;
        for(auto&mob:game.mobs){
            auto&bullet=game.bullets[i];
            if((bullet.x-(bullet.facing?1:-1)==mob.x||bullet.x==mob.x)&&bullet.y==mob.y&&bullet.world==mob.world&&mob.world==player.world&&mob.hp>0&&!gamerule["no_monster"]&&game.bullets[i].name=="player"){
                game.bullets.erase(game.bullets.begin()+i);
                mob.hp-=(player.attack_power*3)>>1;
                i--;
                ok=1;
                break;
            }
        }
        if(!ok&&(game.bullets[i].x-(game.bullets[i].facing?1:-1)==player.x||game.bullets[i].x==player.x)&&game.bullets[i].y==player.y&&game.bullets[i].world==player.world&&game.bullets[i].name!="player"){
            player.die="你被"+game.bullets[i].name+"用子弹射杀了"; 
            game.bullets.erase(game.bullets.begin()+i);
            i--;
            player.hp-=30;
        }
    }
    for(size_t i=0;i<game.bullets.size();i++){
        if(game.bullets[i].x<=-30||game.bullets[i].x>=230){
            game.bullets.erase(game.bullets.begin()+i);
            i--; 
        }
    }
    if(player.hp<player.last_hp){
        player.hit=1;
        player.hp+=round(double(player.last_hp-player.hp)*(double)(player.max_hp-player.defense_power)/(double)(player.max_hp));
    }
    else player.hit=0;
    player.last_hp=player.hp;
    for(auto&mob:game.mobs){
        if(mob.hp<mob.last_hp)mob.hit=1;
        else mob.hit=0;
        mob.last_hp=mob.hp;
    }
    if(player.hp<=0&&player.mode==1){
        clear();
        slowly_type(player.die,100);
        sleep_ms(1000);
        if(hasone()){
            do{
                player.x=getrand(gevent,0,scw-1);
                player.y=getrand(gevent,0,sch-1);
            }while(dt(player.x,player.y,player.world)||dt(player.x,player.y+1,player.world)!=1);
        }
        return 1;
    }
    if(player.hp<=0&&player.mode==2){
        remove((game.name+".mycoinssave").c_str());
        clear();
        slowly_type(player.die+"\n很遗憾，你丢失了极限世界",100);
        exit(0);
    }
    if(gamerule["creative_mode"])player.hit=0,player.hp=player.max_hp;
    return 0;
}
bool read(){
    check_coin();
    if(kd(VK_RIGHT))player.place_x++;
    if(kd(VK_LEFT))player.place_x--;
    if(kd(VK_DOWN))player.place_y++;
    if(kd(VK_UP))player.place_y--;

    if(player.place_y<0)player.place_y=0;
    if(player.place_x<0)player.place_x=0;
    if(player.place_y>19)player.place_y=19;
    if(player.place_x>39)player.place_x=39;

    int r_place_x=player.x-20+player.place_x,r_place_y=player.y-10+player.place_y;

    for(int i=0;i<block_type_count;i++)if(kd(0x60+i))player.slot=i;
    if(r_place_x>=0&&r_place_y>=0&&r_place_x<scw&&r_place_y<sch){
        if(kd(key_pos["dig_block"])&&dt(r_place_x,r_place_y,player.world)!=0)player.block[dt(r_place_x,r_place_y,player.world)]++,dt(r_place_x,r_place_y,player.world)=0;
        for(int i=1;i<block_type_count;i++)if(kd(to_string(i)[0])&&gamerule["creative_mode"])dt(r_place_x,r_place_y,player.world)=i;
        for(int i=1;i<block_type_count;i++)if(kd(to_string(i)[0])&&!gamerule["creative_mode"]&&player.block[i]&&dt(r_place_x,r_place_y,player.world)!=i)dt(r_place_x,r_place_y,player.world)=i,player.block[i]--;
    }
    if(kd(key_pos["jump"])&&(dt(player.x,player.y+1,player.world)==1||dt(player.x,player.y,player.world)==4||dt(player.x,player.y,player.world)==3)&&!gamerule["creative_mode"]&&dt(player.x,player.y-1,player.world)!=4&&dt(player.x,player.y-1,player.world)!=3)player.is_jumping=1,player.jump_height=player.y-7;
    if(kd(key_pos["jump"])&&gamerule["creative_mode"])player.y--;

    if(dt(player.x,player.y+1,player.world)!=1&&!player.is_jumping&&!gamerule["creative_mode"]&&player.y<sch)player.y++;
    if(player.squat&&dt(player.x,player.y+1,player.world)!=1&&!player.is_jumping&&!gamerule["creative_mode"]&&player.y<sch)player.y++;

    if(player.y>=sch&&!gamerule["creative_mode"])player.y++;
    
    if(kd(key_pos["jump"])&&!gamerule["creative_mode"]&&dt(player.x,player.y-1,player.world)==4)player.y-=1;
    if(kd(key_pos["jump"])&&!gamerule["creative_mode"]&&dt(player.x,player.y-1,player.world)==4)player.y-=1;
    
    if(kd(key_pos["jump"])&&!gamerule["creative_mode"]&&dt(player.x,player.y-1,player.world)==3)player.y-=1;
    if(kd(key_pos["jump"])&&!gamerule["creative_mode"]&&dt(player.x,player.y-1,player.world)==3)player.y-=1;

    if(kd(key_pos["left"])&&dt(player.x-1,player.y,player.world)!=1&&!gamerule["creative_mode"])player.x--,player.facing=0;
    if(kd(key_pos["left"])&&gamerule["creative_mode"])player.x--,player.facing=0;

    if(kd(key_pos["right"])&&dt(player.x+1,player.y,player.world)!=1&&!gamerule["creative_mode"])player.x++,player.facing=1;
    if(kd(key_pos["right"])&&gamerule["creative_mode"])player.x++,player.facing=1;

    check_coin();

    if(kd(key_pos["speed_up"])&&kd(key_pos["left"])&&dt(player.x-1,player.y,player.world)!=1&&!gamerule["creative_mode"])player.x--,player.facing=0;
    if(kd(key_pos["speed_up"])&&kd(key_pos["left"])&&gamerule["creative_mode"])player.x--,player.facing=0;

    if(kd(key_pos["speed_up"])&&kd(key_pos["right"])&&dt(player.x+1,player.y,player.world)!=1&&!gamerule["creative_mode"])player.x++,player.facing=1;
    if(kd(key_pos["speed_up"])&&kd(key_pos["right"])&&gamerule["creative_mode"])player.x++,player.facing=1;

    player.is_fighting=kd(key_pos["fight"]);

    if(kd(key_pos["squat"])&&!gamerule["creative_mode"])player.squat=1;
    if(!kd(key_pos["squat"])&&!gamerule["creative_mode"])player.squat=0;
    if(kd(key_pos["squat"])&&gamerule["creative_mode"])player.y++;

    if(kd(key_pos["throw"])){
        if(player.block[player.slot]){
            int offset=(player.facing?1:-1);
            bool found=0;
            for(auto&drop:game.drops){
                if(drop.x==player.x+offset&&drop.y==player.y&&drop.world==player.world){
                    for(auto&block:drop.block){
                        if(block.first==player.slot){
                            found=1;
                            block.second+=player.block[player.slot];
                            break;
                        }
                    }
                    if(!found)drop.block.push_back({player.slot,player.block[player.slot]});
                    found=1;
                    break;
                }
            }
            if(!found)game.drops.push_back({player.x+offset,player.y,player.world,{{player.slot,player.block[player.slot]}}});
            player.block[player.slot]=0;
        }
    }

    if(player.x>=scw)player.x=scw-1;
    if(player.x<=-1)player.x=0;

    if(kd(VK_ESCAPE))return 1;

    if(player.jump_height>player.y)player.is_jumping=0;
    
    if(player.is_jumping==1){
        if(dt(player.x,player.y-1,player.world)==1)player.is_jumping=0;
        else player.y--;
    }

    if(dt(player.x,player.y,player.world)==4)player.is_jumping=0,player.jump_height=0;

    if(kd(key_pos["shop_buy"])&&dt(player.x,player.y,player.world)==6){
        clear();
        while(kd(key_pos["shop_buy"]))sleep_ms(10);
        cout<<"商店\n";
        for(int i=0;i<block_type_count;i++)cout<<block_info[{player.world,i}].name<<':'<<block_info[{0,i}].price<<"金币("<<i<<")\n";
        while(_kbhit())_getch();
        show_cursor();
        int id,count;
        cin>>id>>count;
        hide_cursor();
        if(cin.fail()){
            cin.clear();
            cin.ignore(INT_MAX,'\n');
            clear();
            cout<<"输入无效！\n";
            sleep_ms(1000);
        }else if(id>=0&&id<block_type_count&&count>=0&&count<=(INT_MAX/block_info[{0,id}].price)-10){
            if(player.score<block_info[{0,id}].price*count)cout<<"赶出去!",sleep_ms(1000);
            else player.score-=block_info[{0,id}].price*count,player.block[id]+=count;
        }
    }
    
    if(kd(key_pos["shop_sell"])&&dt(player.x,player.y,player.world)==6){
        clear();
        while(kd(key_pos["shop_sell"]))sleep_ms(10);
        cout<<"收货\n";
        for(int i=1;i<block_type_count;i++)cout<<block_info[{player.world,i}].name.c_str()<<':'<<block_info[{0,i}].price<<"金币("<<i<<")\n";
        while(_kbhit())_getch();
        show_cursor();
        int id,count;
        cin>>id>>count;
        hide_cursor();
        if(cin.fail()){
            cin.clear();
            cin.ignore(INT_MAX,'\n');
            clear();
            cout<<"输入无效！\n";
            sleep_ms(1000);
        }else if(id>=1&&id<block_type_count&&count>=0&&count<=(INT_MAX/block_info[{0,id}].price)-10){
            if(player.block[id]<count)cout<<"赶出去!",sleep_ms(1000);
            else player.score+=block_info[{0,id}].price*count,player.block[id]-=count;
        }
    }

    if(kd(key_pos["shop_buy"])&&dt(player.x,player.y,player.world)==9){
        clear();
        while(kd(key_pos["shop_buy"]))sleep_ms(10);
        while(_kbhit())_getch();
        int attack_pri=(1<<player.attack_shop_buy_count)*100;
        int attack_add_power=player.attack_shop_buy_count*5+5;
        int defense_pri=(1<<player.defense_shop_buy_count)*100;
        int defense_add_power=50/pow(2,player.defense_shop_buy_count+1);
        cout<<"选择:\n";
        cout<<"1.需要消耗"<<attack_pri<<"金币才能升到下一级(增加"<<attack_add_power<<"点攻击力)\n";
        cout<<"2.需要消耗"<<defense_pri<<"金币才能升到下一级(增加"<<defense_add_power<<"%伤害吸收)\n";
        cout<<"3.子弹3金币一颗\n";
        cout<<"4.退出";
        char choice=_getch();
        while(!(choice=='1'||choice=='2'||choice=='3'||choice=='4')){
            clear();
            cout<<"请按1、2、3或4";
            sleep_ms(1000);
            clear();
            cout<<"选择:\n";
            cout<<"1.需要消耗"<<attack_pri<<"金币才能升到下一级(增加"<<attack_add_power<<"点攻击力)\n";
            cout<<"2.需要消耗"<<defense_pri<<"金币才能升到下一级(增加"<<defense_add_power<<"%伤害吸收)\n";
            cout<<"3.子弹3金币一颗\n";
            cout<<"4.退出";
            choice=_getch();
        }
        if(choice=='1'){
            if(player.attack_shop_buy_count>=6){
                clear();
                cout<<"你已经够强了,去征服世界吧";
                sleep_ms(1000);
            }else if(player.score>=attack_pri){
                player.score-=attack_pri;
                player.attack_shop_buy_count++;
                player.attack_power+=attack_add_power;
            }else{
                clear();
                cout<<"赶出去!";
                sleep_ms(1000);
            }
        }
        if(choice=='2'){
            if(player.defense_shop_buy_count>=5){
                clear();
                cout<<"你已经够强了,去征服世界吧";
                sleep_ms(1000);
            }else if(player.score>=defense_pri){
                player.score-=defense_pri;
                player.defense_shop_buy_count++;
                player.defense_power-=defense_add_power;
            }else{
                clear();
                cout<<"赶出去!";
                sleep_ms(1000);
            }
        }
        if(choice=='3'){
            clear();
            cout<<"请输入数量:";
            int count;
            cin>>count;
            if(cin.fail()||count<0){
                cin.clear();
                cin.ignore(INT_MAX,'\n');
                clear();
                cout<<"输入无效！\n";
                sleep_ms(1000);
            }else if(player.score>=3*count){
                player.score-=3*count;
                player.bullet_count+=count;
            }else{
                clear();
                cout<<"赶出去!";
                sleep_ms(1000);
            }
        }
    }

    if(kd(key_pos["shoot"])){
        if(player.bullet_count||gamerule["creative_mode"]){
            if(!gamerule["creative_mode"])player.bullet_count--;
            game.bullets.push_back({player.x,player.y,player.world,player.facing,"player"});
        }
    }
    
    if(kd(key_pos["cmd"])&&player.mode==2){
        clear();
        while(kd(key_pos["cmd"]))sleep_ms(10);
        cout<<"极限世界不能使用指令\n";
        sleep_ms(2000);
    }
    
    if(kd(key_pos["cmd"])&&player.mode==1){
        clear();
        while(_kbhit())_getch();
        while(kd(key_pos["cmd"]))sleep_ms(10);
        cout<<"请输入指令(用help查看帮助):\n";
        show_cursor();
        string cmd;
        cin>>cmd;
        if(cin.fail()){
            cin.clear();
            cin.ignore(INT_MAX,'\n');
            clear();
            cout<<"输入无效！\n";
            sleep_ms(1000);
        }else{
            if(cmd=="gamerule"){
                string name;
                int val;
                cin>>name>>val;
                if(cin.fail()){
                    cin.clear();
                    cin.ignore(INT_MAX,'\n');
                    clear();
                    cout<<"输入无效！\n";
                    sleep_ms(1000);
                }else if(gamerule.count(name))gamerule[name]=val;
                
            }
            if(cmd=="listgamerule"){
                for(auto&i:gamerule)cout<<i.first<<' '<<i.second<<'\n';
                _getch();
            }
            if(cmd=="fill"){
                int id;
                cin>>id;
                if(cin.fail()){
                    cin.clear();
                    cin.ignore(INT_MAX,'\n');
                    clear();
                    cout<<"输入无效！\n";
                    sleep_ms(1000);
                }else if(id>=0&&id<block_type_count){
                    for(int i=1;i<sch-1;i++){
                        for(int j=0;j<scw;j++){
                            dt(j,i,player.world)=id;
                        }
                    }
                }
            }
            if(cmd=="give"){
                int id,count;
                cin>>id>>count;
                if(cin.fail()){
                    cin.clear();
                    cin.ignore(INT_MAX,'\n');
                    clear();
                    cout<<"输入无效！\n";
                    sleep_ms(1000);
                }else if(id>=0&&id<block_type_count&&player.block[id]+count>=0&&player.block[id]+count<1000000000){
                    player.block[id]+=count;
                }else{
                    clear();
                    cout<<"方块编号或给予数量越界";
                    sleep_ms(1000);
                    clear();
                }
            }
            if(cmd=="save"){
                cout<<"请输入存档名字：";
                string new_name;
                cin>>new_name;
                if(cin.fail()){
                    cin.clear();
                    cin.ignore(INT_MAX,'\n');
                    clear();
                    cout<<"输入无效！\n";
                    sleep_ms(1000);
                }else{
                    if(!save(new_name))cout<<"存档成功！\n";
                    else cout<<"无法创建文件或文件已被占用";
                    sleep_ms(1000);
                }
            }
            if(cmd=="load"){
                save(game.name);
                cout<<"请输入存档名字：";
                string new_name;
                cin>>new_name;
                if(cin.fail()){
                    cin.clear();
                    cin.ignore(INT_MAX,'\n');
                    clear();
                    cout<<"输入无效！\n";
                    sleep_ms(1000);
                }else{
                    if(!load(new_name))cout<<"读档成功！\n",game.name=new_name;
                    else cout<<"文件不存在或已被占用";
                    sleep_ms(1000);
                }
            }
            if(cmd=="over_world"){
                if(player.world==1){
                    dt(player.x+1,player.y,player.world)=7;
                    player.world=0;
                }
            }
            if(cmd=="nether"){
                if(player.world==0){
                    dt(player.x+1,player.y,player.world)=7;
                    player.world=1;
                }
            }
            if(cmd=="kill"){
                player.hp=-100;
                player.die="你被命令杀死了";
            }
            if(cmd=="seed"){
                cout<<"种子:"<<game.seed;
                while(!_kbhit());
            }
            if(cmd=="tp"){
                int xx,yy;
                cin>>xx>>yy;
                if(cin.fail()){
                    cin.clear();
                    cin.ignore(INT_MAX,'\n');
                    clear();
                    cout<<"输入无效！\n";
                    sleep_ms(1000);
                }else if(xx>=0&&xx<scw&&yy>=0&&yy<sch){
                    player.x=xx;
                    player.y=yy;
                }else{
                    cout<<"坐标越界！\n";
                    sleep_ms(1000);
                }
            }
            if(cmd=="help"){
                cout<<R"(
gamerule 游戏规则 值        修改游戏规则
listgamerule            列出所有游戏规则
fill     方块类型     把玩家所在世界填充
give     方块类型 数量      给予玩家方块
save     存档名                     存档
load     存档名                     读档
over_world              传送玩家至主世界
nether                    传送玩家至下界
kill                在生存模式下杀死玩家
seed                            查看种子
tp       x坐标  y坐标 传送至:x坐标,y坐标
help                            查看帮助 
)";
                _getch();
            }
            hide_cursor();
            clear();
        }
    }
    return 0;
}
int main(){
    init_game();
    while(1){
        start:
        clear();
        cout<<"选择:\n";
        cout<<"1.开始游戏\n";
        cout<<"2.设置\n";
        cout<<"3.退出\n";
        int choose=_getch()-'0';
        if(choose==1){
            while(1){
                while(1){
                    long long s=get_ms();
                    print();
                    get_color(15);
                    if(read()){
                        while(_kbhit())_getch();
                        save(game.name);
                        goto start;
                    }
                    if(move())break;
                    sleep_ms(max(1000./(game.target_tps*1.)+s-get_ms(),0.));
                    if(get_ms()-s==0)game.tps=game.target_tps;
                    else game.tps=1000/(get_ms()-s);
                }
                player.is_jumping=0,player.hp=player.max_hp;
                save(game.name);
            }
        }else if(choose==2){
            settings();
        }else if(choose==3){
            return 0;
        }else{
            clear();
            cout<<"请按1、2或3\n";
            sleep_ms(1000);
        }
    }
    return 0;
}
