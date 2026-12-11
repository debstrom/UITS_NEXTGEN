#include<bits/stdc++.h>
using namespace std;
int main(int argc,char**argv){
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if(argc<4) return 1;
    int n=stoi(argv[1]),q=stoi(argv[2]);
    mt19937 rng(stoul(argv[3]));
    bool full=argc>4;
    auto pick=[&](int lo,int hi){return lo+(int)(rng()%(unsigned)(hi-lo+1));};
    int w=(int)sqrt((double)n);
    vector<array<int,3>> edges;
    for(int u=1;u<=n;u++){
        vector<int> next;
        if(u%w) next.push_back(u+1);
        next.push_back(u+w);
        for(int v:next){
            if(v>n) continue;
            int t=pick(20,120);
            edges.push_back({u,v,t});
            if(pick(1,100)>5) edges.push_back({v,u,t});
        }
    }
    while(edges.size()>600000){
        int i=rng()%edges.size();
        edges[i]=edges.back();
        edges.pop_back();
    }
    cout<<n<<' '<<edges.size()<<" 300 150\n";
    for(auto&e:edges) cout<<e[0]<<' '<<e[1]<<' '<<e[2]<<'\n';
    for(int i=0;i<300;i++) cout<<pick(1,n)<<'\n';
    for(int i=0;i<150;i++){
        int node=pick(1,n),beds=full?0:pick(5,50);
        cout<<node<<' '<<beds<<'\n';
    }
    cout<<q<<'\n';
    long long now=0;
    vector<array<int,3>> shut;
    for(int i=0;i<q;i++){
        now+=pick(10,90);
        int r=pick(1,100);
        if(r<=60){
            int x=pick(1,n);
            cout<<now<<" CALL "<<x<<(pick(0,1)?" CRITICAL\n":" NORMAL\n");
        }else if(r<=75){
            auto e=edges[rng()%edges.size()];
            shut.push_back(e);
            cout<<now<<" CLOSE "<<e[0]<<' '<<e[1]<<'\n';
        }else if(r<=85&&!shut.empty()){
            int k=rng()%shut.size();
            cout<<now<<" OPEN "<<shut[k][0]<<' '<<shut[k][1]<<'\n';
            shut.erase(shut.begin()+k);
        }else if(full) cout<<now<<" CLOSE "<<edges[0][0]<<' '<<edges[0][1]<<'\n';
        else cout<<now<<" DISCHARGE "<<pick(1,150)<<'\n';
    }

    return 0;
}
