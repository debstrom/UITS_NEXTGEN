#include<bits/stdc++.h>
using namespace std;

const long long INF=LLONG_MAX/4;

struct Edge{int u,v,t;};
struct Amb{int station,hospital,state;long long until;bool stranded;};
struct Expected{
    string head;
    bool dispatched=false,outage=false;
    int start=0,patient=0,end=0;
    long long total=0;
    vector<char> closed;
};

vector<long long> bellmanFord(int n,const vector<Edge>&E,const vector<char>&closed,int source,bool hops){
    vector<long long> d(n+1,INF);
    d[source]=0;
    bool changed=true;
    while(changed){
        changed=false;
        for(size_t i=0;i<E.size();i++){
            if(closed[i]) continue;
            long long w=hops?1:E[i].t;
            if(d[E[i].u]+w<d[E[i].v]){
                d[E[i].v]=d[E[i].u]+w;
                changed=true;
            }
        }
    }
    return d;
}

int main(){
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

#ifdef _WIN32
    string engine="ambulance.exe";
#else
    string engine="./ambulance";
#endif
    int failures=0;
    long long checked=0;
    for(int seed=0;seed<3000;seed++){
        mt19937 rng(seed);
        auto pick=[&](int lo,int hi){return lo+(int)(rng()%(unsigned)(hi-lo+1));};
        int n=pick(2,12),m=pick(1,35),a=pick(1,4),h=pick(1,4);
        vector<Edge> E(m);
        for(auto&e:E){
            e.u=pick(1,n);
            e.v=pick(1,n);
            int kind=pick(0,2);
            e.t=kind==0?pick(1,900):kind==1?100:200;
        }
        vector<Amb> A(a);
        for(auto&x:A) x={pick(1,n),0,0,0,false};
        vector<int> node(h),beds(h);
        for(int j=0;j<h;j++){
            node[j]=pick(1,n);
            beds[j]=pick(0,3);
        }
        ostringstream in;
        in<<n<<' '<<m<<' '<<a<<' '<<h<<'\n';
        for(auto&e:E) in<<e.u<<' '<<e.v<<' '<<e.t<<'\n';
        for(auto&x:A) in<<x.station<<'\n';
        for(int j=0;j<h;j++) in<<node[j]<<' '<<beds[j]<<'\n';
        in<<30<<'\n';
        vector<char> closed(m,0);
        bool outage=false;
        long long now=0;
        vector<Expected> expected;
        for(int k=0;k<30;k++){
            now+=pick(1,600);
            int r=pick(1,100);
            if(r<=55){
                int p=pick(1,n);
                bool critical=pick(0,1);
                in<<now<<" CALL "<<p<<(critical?" CRITICAL\n":" NORMAL\n");
                for(auto&x:A){
                    if(x.state==1&&x.until<=now&&!x.stranded){
                        long long d=bellmanFord(n,E,closed,node[x.hospital],outage)[x.station];
                        if(d==INF) x.stranded=true;
                        else{
                            x.until+=outage?d*60:d;
                            x.state=2;
                        }
                    }
                    if(x.state==2&&x.until<=now) x.state=0;
                }
                Expected res;
                bool anyFree=false;
                long long d1=INF,d2=INF;
                int best=-1,hosp=-1;
                for(int i=0;i<a;i++){
                    if(A[i].state) continue;
                    anyFree=true;
                    long long d=bellmanFord(n,E,closed,A[i].station,outage)[p];
                    if(d<d1){
                        d1=d;
                        best=i;
                    }
                }
                if(!anyFree) res.head="NO AMBULANCE AVAILABLE";
                else if(best<0) res.head="NO AMBULANCE CAN REACH PATIENT";
                else{
                    vector<long long> dp=bellmanFord(n,E,closed,p,outage);
                    for(int j=0;j<h;j++){
                        if(beds[j]<=0) continue;
                        if(critical&&!outage&&dp[node[j]]>1200) continue;
                        if(dp[node[j]]<d2){
                            d2=dp[node[j]];
                            hosp=j;
                        }
                    }
                    if(hosp<0) res.head="NO HOSPITAL WITHIN LIMIT";
                    else{
                        res.head="ambulance A"+to_string(best+1)+" hospital H"+to_string(hosp+1);
                        if(outage) res.head+=" segments "+to_string(d1+d2)+(critical?" LIMIT UNVERIFIED":"");
                        else res.head+=" time "+to_string(d1+d2)+" ("+to_string(d1)+"+"+to_string(d2)+")";
                        res.dispatched=true;
                        res.outage=outage;
                        res.start=A[best].station;
                        res.patient=p;
                        res.end=node[hosp];
                        res.total=d1+d2;
                        res.closed=closed;
                        beds[hosp]--;
                        A[best].state=1;
                        A[best].hospital=hosp;
                        A[best].until=now+(outage?(d1+d2)*60:d1+d2);
                    }
                }
                expected.push_back(res);
            }else if(r<=80){
                bool close=r<=70;
                Edge e=E[rng()%m];
                in<<now<<(close?" CLOSE ":" OPEN ")<<e.u<<' '<<e.v<<'\n';
                for(int i=0;i<m;i++) if(E[i].u==e.u&&E[i].v==e.v) closed[i]=close;
                if(!close) for(auto&x:A) x.stranded=false;
            }else if(r<=92){
                int j=pick(1,h);
                in<<now<<" DISCHARGE "<<j<<'\n';
                beds[j-1]++;
            }else{
                outage=pick(0,1);
                in<<now<<" OUTAGE "<<(outage?"ON\n":"OFF\n");
            }
        }
        ofstream("check_in.txt")<<in.str();
        for(string flag:{""," --cache"}){
            bool ok=system((engine+flag+" < check_in.txt > check_out.txt 2> check_err.txt").c_str())==0;
            ifstream out("check_out.txt");
            string line;
            size_t k=0;
            while(getline(out,line)){
                if(line.rfind("t=",0)!=0) continue;
                if(k>=expected.size()){
                    ok=false;
                    break;
                }
                Expected&x=expected[k++];
                checked++;
                if(line.substr(line.find(": ")+2)!=x.head){
                    ok=false;
                    break;
                }
                if(!x.dispatched) continue;
                getline(out,line);
                istringstream rs(line.substr(line.find(':')+1));
                vector<int> route;
                for(int v;rs>>v;) route.push_back(v);
                if(route.empty()||route.front()!=x.start||route.back()!=x.end||find(route.begin(),route.end(),x.patient)==route.end()) ok=false;
                long long cost=0;
                for(size_t i=1;i<route.size();i++){
                    long long w=INF;
                    for(int e=0;e<m;e++) if(!x.closed[e]&&E[e].u==route[i-1]&&E[e].v==route[i]) w=min(w,(long long)E[e].t);
                    if(w==INF) ok=false;
                    else cost+=x.outage?1:w;
                }
                if(cost!=x.total) ok=false;
            }
            if(k!=expected.size()) ok=false;
            if(!ok) failures++;
        }
    }
    remove("check_in.txt");
    remove("check_out.txt");
    remove("check_err.txt");
    cout<<"cases 3000 modes 2 calls checked "<<checked<<" failures "<<failures<<'\n';

    return 0;
}
