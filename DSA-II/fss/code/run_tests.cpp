#include<bits/stdc++.h>
using namespace std;
int main(){
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

#ifdef _WIN32
    string engine="ambulance.exe";
#else
    string engine="./ambulance";
#endif
    struct Test{
        string name,input;
        vector<string> expected;
    };
    vector<Test> tests={
        {"01_unreachable","3 2 1 1\n1 2 100\n2 3 100\n1\n3 5\n2\n0 CLOSE 1 2\n1 CALL 2 NORMAL\n",{"NO AMBULANCE CAN REACH PATIENT"}},
        {"02_all_full","3 2 1 1\n1 2 100\n2 3 100\n1\n3 0\n1\n0 CALL 2 NORMAL\n",{"NO HOSPITAL WITHIN LIMIT"}},
        {"03_tie","4 3 1 2\n1 2 50\n2 3 300\n2 4 300\n1\n3 1\n4 1\n1\n0 CALL 2 NORMAL\n",{"ambulance A1 hospital H1 time 350 (50+300)","route: 1 2 3"}},
        {"04_critical_far","3 2 1 1\n1 2 50\n2 3 1201\n1\n3 1\n1\n0 CALL 2 CRITICAL\n",{"NO HOSPITAL WITHIN LIMIT"}},
        {"05_outage","5 6 1 1\n1 2 60\n2 3 100\n3 4 100\n4 5 100\n2 5 900\n5 1 60\n1\n5 3\n3\n0 CALL 2 NORMAL\n5000 OUTAGE ON\n5001 CALL 2 NORMAL\n",{"time 360 (60+300)","route: 1 2 3 4 5","segments 2","route: 1 2 5"}},
        {"06_limit_1200","3 2 1 1\n1 2 50\n2 3 1200\n1\n3 1\n1\n0 CALL 2 CRITICAL\n",{"time 1250 (50+1200)"}},
        {"07_discharge","3 3 1 1\n1 2 100\n2 3 100\n3 1 100\n1\n3 1\n4\n0 CALL 2 NORMAL\n1000 CALL 2 NORMAL\n1001 DISCHARGE 1\n1002 CALL 2 NORMAL\n",{"t=0 CALL 2 NORMAL: ambulance A1","t=1000 CALL 2 NORMAL: NO HOSPITAL","t=1002 CALL 2 NORMAL: ambulance A1"}},
        {"08_busy","3 3 1 1\n1 2 100\n2 3 100\n3 1 100\n1\n3 9\n3\n0 CALL 2 NORMAL\n299 CALL 2 NORMAL\n300 CALL 2 NORMAL\n",{"t=299 CALL 2 NORMAL: NO AMBULANCE AVAILABLE","t=300 CALL 2 NORMAL: ambulance A1"}},
        {"09_reopen","3 2 1 1\n1 2 100\n2 3 100\n1\n3 5\n4\n0 CLOSE 2 3\n1 CALL 2 NORMAL\n2 OPEN 2 3\n3 CALL 2 NORMAL\n",{"t=1 CALL 2 NORMAL: NO HOSPITAL","t=3 CALL 2 NORMAL: ambulance A1"}},
        {"10_example","6 9 2 2\n1 4 100\n4 3 150\n2 3 300\n3 4 150\n4 5 500\n3 6 200\n6 5 100\n5 1 250\n6 2 400\n1\n2\n5 2\n6 0\n3\n0 CALL 3 CRITICAL\n1000 CLOSE 6 5\n1001 CALL 3 CRITICAL\n",{"time 550 (250+300)","route: 1 4 3 6 5","time 900 (250+650)","route: 1 4 3 4 5"}}
    };
    filesystem::create_directories("tests");
    int passed=0;
    for(auto&t:tests){
        string path="tests/"+t.name+".txt";
        ofstream(path)<<t.input;
        bool ok=true;
        for(string flag:{""," --cache"}){
            if(system((engine+flag+" < "+path+" > test_out.txt 2> test_err.txt").c_str())!=0) ok=false;
            stringstream ss;
            ss<<ifstream("test_out.txt").rdbuf();
            string out=ss.str();
            size_t at=0;
            for(auto&e:t.expected){
                at=out.find(e,at);
                if(at==string::npos){
                    ok=false;
                    break;
                }
            }
        }
        passed+=ok;
        cout<<t.name<<(ok?" PASS\n":" FAIL\n");
    }
    cout<<passed<<"/"<<tests.size()<<" passed\n";
    remove("test_out.txt");
    remove("test_err.txt");

    return 0;
}
