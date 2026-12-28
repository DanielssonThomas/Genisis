// Check each settler's own routes. A carried serving buys time but cannot
// establish a continuing supply. Only a witness can report an empty crop.
std::string aspiration() const {
    bool needsFood=false,needsShelter=false;
    for(int i=0;i<size();++i){
        if(!member(i)) continue;
        const auto& p=people[i];
        if(p.thirst>=.96 || knownNode(i,2)<0) return "Secure reliable water for everyone";
        if(p.hunger>=.96 || knownNode(i,3)<0 ||
           (ecology() && !harvest[Berries].units && sees(p,resources[1]))) needsFood=true;
        if(place(i)<0) needsShelter=true;
    }
    if(needsFood) return "Secure food for everyone";
    if(needsShelter) return "Provide a dry bed for everyone";
    return "Maintain food and water supplies";
}
