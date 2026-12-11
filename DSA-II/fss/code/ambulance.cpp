#include<bits/stdc++.h>
#ifdef __linux__
#include<sys/resource.h>
#endif
using namespace std;

const long long INF=LLONG_MAX/4;
const long long LIMIT=1200;
const long long OUTAGE_SECONDS=60;

struct Graph{
    vector<int> head,to,w,id;
    void build(int n,const vector<int>&from,const vector<int>&dest,const vector<int>&t){
        int m=from.size();
        head.assign(n+2,0);
        to.resize(m);
        w.resize(m);
        id.resize(m);
        for(int u:from) head[u+1]++;
        for(int i=1;i<=n+1;i++) head[i]+=head[i-1];
        vector<int> pos(head.begin(),head.end());
        for(int e=0;e<m;e++){
            int p=pos[from[e]]++;
            to[p]=dest[e];
            w[p]=t[e];
            id[p]=e;
        }
    }
};

struct Search{
    vector<long long> dist;
    vector<int> par,seen;
    int stamp=0;
    void init(int n){
        dist.assign(n+1,INF);
        par.assign(n+1,-1);
        seen.assign(n+1,0);
    }
    long long get(int v)const{
        return seen[v]==stamp?dist[v]:INF;
    }
    void set(int v,long long d,int p){
        seen[v]=stamp;
        dist[v]=d;
        par[v]=p;
    }
    template<class F>
    pair<int,int> nearest(const Graph&g,const vector<char>&closed,int s,bool hops,long long bound,F pick){
        stamp++;
        set(s,0,-1);
        pair<int,int> best={-1,INT_MAX};
        long long bestD=INF;
        priority_queue<pair<long long,int>,vector<pair<long long,int>>,greater<pair<long long,int>>> pq;
        deque<int> fifo;
        if(hops) fifo.push_back(s);
        else pq.push({0,s});
        while(hops?!fifo.empty():!pq.empty()){
            int u;
            long long d;
            if(hops){
                u=fifo.front();
                fifo.pop_front();
                d=dist[u];
            }else{
                d=pq.top().first;
                u=pq.top().second;
                pq.pop();
                if(d!=dist[u]) continue;
            }
            if(d>bestD||d>bound) break;
            int c=pick(u);
            if(c>=0&&c<best.second){
                best={u,c};
                bestD=d;
            }
            for(int i=g.head[u];i<g.head[u+1];i++){
                if(closed[g.id[i]]) continue;
                int v=g.to[i];
                long long nd=d+(hops?1:g.w[i]);
                if(nd<get(v)){
                    set(v,nd,u);
                    if(hops) fifo.push_back(v);
                    else pq.push({nd,v});
                }
            }
        }
        return best;
    }
    vector<int> chain(int v)const{
        vector<int> p;
        for(;v!=-1;v=par[v]) p.push_back(v);
        return p;
    }
};

struct Tree{
    vector<int> dist,next;
    bool dirty=true;
};

struct Ambulance{
    int station,hospital=-1,state=0;
    long long until=0;
    bool stranded=false;
};

int main(int argc,char**argv){
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    bool cacheMode=argc>1&&string(argv[1])=="--cache";
    int n,m,a,h;
    if(!(cin>>n>>m>>a>>h)) return 1;
    vector<int> from(m),dest(m),t(m);
    for(int i=0;i<m;i++) cin>>from[i]>>dest[i]>>t[i];
    Graph fwd,rev;
    fwd.build(n,from,dest,t);
    rev.build(n,dest,from,t);
    vector<char> closed(m,0);

    vector<Ambulance> amb(a+1);
    vector<vector<int>> stationAt(n+1),hospitalAt(n+1);
    for(int i=1;i<=a;i++){
        cin>>amb[i].station;
        stationAt[amb[i].station].push_back(i);
    }
    vector<int> hnode(h+1),beds(h+1);
    for(int i=1;i<=h;i++){
        cin>>hnode[i]>>beds[i];
        hospitalAt[hnode[i]].push_back(i);
    }

    Search toPatient,toHospital,back;
    toPatient.init(n);
    toHospital.init(n);
    back.init(n);
    vector<Tree> trees(cacheMode?h+1:0);
    long long rebuilds=0;

    auto freeAmbulance=[&](int u){
        for(int i:stationAt[u]) if(amb[i].state==0) return i;
        return -1;
    };
    auto freeHospital=[&](int u){
        for(int i:hospitalAt[u]) if(beds[i]>0) return i;
        return -1;
    };

    auto rebuild=[&](int j){
        Tree&tr=trees[j];
        tr.dist.assign(n+1,INT_MAX);
        tr.next.assign(n+1,-1);
        priority_queue<pair<int,int>,vector<pair<int,int>>,greater<pair<int,int>>> pq;
        tr.dist[hnode[j]]=0;
        pq.push({0,hnode[j]});
        while(!pq.empty()){
            auto [d,u]=pq.top();
            pq.pop();
            if(d!=tr.dist[u]) continue;
            for(int i=rev.head[u];i<rev.head[u+1];i++){
                if(closed[rev.id[i]]) continue;
                int v=rev.to[i];
                if(d+rev.w[i]<tr.dist[v]){
                    tr.dist[v]=d+rev.w[i];
                    tr.next[v]=u;
                    pq.push({tr.dist[v],v});
                }
            }
        }
        tr.dirty=false;
        rebuilds++;
    };

    int freeAmbulances=a;
    long long freeBeds=0;
    for(int i=1;i<=h;i++) freeBeds+=beds[i];

    bool outage=false;
    auto refresh=[&](long long now){
        for(int i=1;i<=a;i++){
            Ambulance&x=amb[i];
            if(x.state==1&&x.until<=now&&!x.stranded){
                int target=x.station;
                auto r=back.nearest(fwd,closed,hnode[x.hospital],outage,INF,[&](int u){return u==target?0:-1;});
                if(r.first<0) x.stranded=true;
                else{
                    long long d=back.dist[r.first];
                    x.until+=outage?d*OUTAGE_SECONDS:d;
                    x.state=2;
                }
            }
            if(x.state==2&&x.until<=now){
                x.state=0;
                freeAmbulances++;
            }
        }
    };

    int q;
    cin>>q;
    int calls=0;
    double total=0,worst=0;
    for(int e=0;e<q;e++){
        long long now;
        string type;
        cin>>now>>type;
        if(type=="CALL"){
            int x;
            string severity;
            cin>>x>>severity;
            auto begin=chrono::steady_clock::now();
            string out="t="+to_string(now)+" CALL "+to_string(x)+" "+severity+": ";
            refresh(now);
            bool critical=severity=="CRITICAL";
            pair<int,int> am={-1,INT_MAX};
            if(freeAmbulances) am=toPatient.nearest(rev,closed,x,outage,INF,freeAmbulance);
            if(!freeAmbulances) out+="NO AMBULANCE AVAILABLE\n";
            else if(am.first<0) out+="NO AMBULANCE CAN REACH PATIENT\n";
            else if(!freeBeds) out+="NO HOSPITAL WITHIN LIMIT\n";
            else{
                long long d1=toPatient.dist[am.first],d2=0;
                int hosp=-1;
                vector<int> leg2;
                if(cacheMode&&!outage){
                    long long best=INF;
                    for(int j=1;j<=h;j++){
                        if(beds[j]<=0) continue;
                        if(trees[j].dirty) rebuild(j);
                        long long d=trees[j].dist[x];
                        if(d!=INT_MAX&&d<best){
                            best=d;
                            hosp=j;
                        }
                    }
                    if(critical&&best>LIMIT) hosp=-1;
                    if(hosp>0){
                        d2=best;
                        for(int v=x;v!=-1;v=trees[hosp].next[v]) leg2.push_back(v);
                    }
                }else{
                    long long bound=critical&&!outage?LIMIT:INF;
                    auto hs=toHospital.nearest(fwd,closed,x,outage,bound,freeHospital);
                    if(hs.first>=0){
                        hosp=hs.second;
                        d2=toHospital.dist[hs.first];
                        leg2=toHospital.chain(hs.first);
                        reverse(leg2.begin(),leg2.end());
                    }
                }
                if(hosp<0) out+="NO HOSPITAL WITHIN LIMIT\n";
                else{
                    vector<int> leg1;
                    for(int v=am.first;v!=-1;v=toPatient.par[v]) leg1.push_back(v);
                    leg1.insert(leg1.end(),leg2.begin()+1,leg2.end());
                    out+="ambulance A"+to_string(am.second)+" hospital H"+to_string(hosp);
                    if(outage) out+=" segments "+to_string(d1+d2)+(critical?" LIMIT UNVERIFIED":"");
                    else out+=" time "+to_string(d1+d2)+" ("+to_string(d1)+"+"+to_string(d2)+")";
                    out+="\n  route:";
                    for(int v:leg1) out+=" "+to_string(v);
                    out+="\n";
                    beds[hosp]--;
                    freeBeds--;
                    freeAmbulances--;
                    Ambulance&y=amb[am.second];
                    y.state=1;
                    y.hospital=hosp;
                    y.until=now+(outage?(d1+d2)*OUTAGE_SECONDS:d1+d2);
                }
            }
            double ms=chrono::duration<double,milli>(chrono::steady_clock::now()-begin).count();
            total+=ms;
            worst=max(worst,ms);
            calls++;
            cout<<out;
        }else if(type=="CLOSE"||type=="OPEN"){
            int u,v;
            cin>>u>>v;
            bool close=type=="CLOSE";
            for(int i=fwd.head[u];i<fwd.head[u+1];i++){
                if(fwd.to[i]!=v||(bool)closed[fwd.id[i]]==close) continue;
                closed[fwd.id[i]]=close;
                for(int j=1;j<(int)trees.size();j++){
                    Tree&tr=trees[j];
                    if(tr.dirty) continue;
                    if(close&&tr.next[u]==v) tr.dirty=true;
                    if(!close&&tr.dist[v]!=INT_MAX&&(long long)tr.dist[v]+fwd.w[i]<tr.dist[u]) tr.dirty=true;
                }
            }
            if(!close) for(auto&x:amb) x.stranded=false;
        }else if(type=="DISCHARGE"){
            int j;
            cin>>j;
            beds[j]++;
            freeBeds++;
        }else if(type=="OUTAGE"){
            string s;
            cin>>s;
            outage=s=="ON";
        }
    }
    long peak=0;
#ifdef __linux__
    rusage ru;
    getrusage(RUSAGE_SELF,&ru);
    peak=ru.ru_maxrss/1024;
#endif
    cerr<<fixed<<setprecision(3)<<"calls="<<calls<<" avg_ms="<<(calls?total/calls:0)<<" max_ms="<<worst<<" peak_mb="<<peak<<" rebuilds="<<rebuilds<<"\n";

    return 0;
}
