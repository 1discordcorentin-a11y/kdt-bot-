#pragma once
#include <algorithm>
#include <cmath>
#include <limits>
#include <string>
#include <unordered_map>

// Use page/control IDs, never the label alone. Clear states when dynamic controls disappear.
class UiMotion {
    std::unordered_map<std::string,float> values;
public:
    bool instant=false;
    static float Step(float current,float target,float dt,float speed=18.f){
        dt=std::clamp(dt,0.f,.05f);
        return current+(target-current)*(1.f-std::exp(-std::max(0.f,speed)*dt));
    }
    float Value(const std::string& id,float target,float dt,float speed=18.f,float initial=std::numeric_limits<float>::quiet_NaN()){
        auto it=values.try_emplace(id,std::isnan(initial)?target:initial).first;
        return it->second=instant?target:Step(it->second,target,dt,speed);
    }
    void Reset(const std::string& id){values.erase(id);}
    void Clear(){values.clear();}
};
