// Included by Storm's journal. Validate the plot before replacing play.
void recordGarden(Record& r,Person& farmer,int now) const {
    auto& bed=farmer.garden;
    r(bed.crop,bed.practice);
    if(bed.practice<0 || bed.practice>10 || bed.crop<Crop::Empty || bed.crop>Crop::Taro){
        r.data.setstate(std::ios::failbit);
        return;
    }
    if(bed.crop==Crop::Empty) return;
    r(bed.x,bed.y,bed.labor,bed.required,bed.ripeAt,bed.tool);
    int total=bed.tool?3:7;
    if(!farmer.skills[Farming] || !withinMap({bed.x,bed.y}) || (continental() && terrain().ocean(bed.x,bed.y)) ||
       bed.required<total-2 || bed.required>total || bed.labor<1 || bed.labor>bed.required ||
       (bed.ripeAt!=0)!=(bed.labor==bed.required) || bed.ripeAt<0 || bed.ripeAt>1LL*now+210 ||
       (bed.ripeAt && !bed.practice)) r.data.setstate(std::ios::failbit);
}
