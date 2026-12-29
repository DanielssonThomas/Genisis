param([switch]$Adverse,[string]$Folder)
$ErrorActionPreference='Stop'

function Confirm-Load($row,$name,$counts){
    if($row.load -ne $name -or $row.resident -ne '1' -or $row.population -ne '1' -or
       $row.visible -ne '1' -or $row.instances -ne '1'){
        throw "Missing single visible resident rack for $name"
    }
    foreach($key in $counts.Keys){
        if($row.$key -cne [string]$counts[$key]){throw "$name $key expected $($counts[$key]), received $($row.$key)"}
    }
}
$full=@{stone=2;fibre=2;sticks=2;oak=1;willow=1;carriedStone=0;carriedFibre=1;carriedSticks=0;carriedOak=0;carriedWillow=0}
$empty=@{stone=0;fibre=0;sticks=0;oak=0;willow=0;carriedStone=2;carriedFibre=3;carriedSticks=2;carriedOak=1;carriedWillow=1}
if($Adverse){
    # One unit stays on the shelf. Total sticks and total willow still balance.
    $bad=[pscustomobject]@{load='Empty';resident='1';population='1';visible='1';instances='1';stone='0';fibre='0';sticks='1';oak='0';willow='1';carriedStone='2';carriedFibre='3';carriedSticks='1';carriedOak='1';carriedWillow='0'}
    Confirm-Load $bad Empty $empty
    throw 'Missed retained willow'
}
if(!$Folder){throw 'Supply the observations directory printed by RackCapture.ps1'}
$rows=@(Import-Csv "$Folder/Loads.csv")
if($rows.Count -ne 2){throw 'Expected exactly two rack observations'}
Confirm-Load $rows[0] Full $full
Confirm-Load $rows[1] Empty $empty
if(!$rows[0].view -or $rows[0].view -ne $rows[1].view){throw 'Rack view changed'}
foreach($stage in 'Full','Empty'){
    $picture=Get-Item "$Folder/$stage.png"
    if($picture.Length -lt 100){throw "Missing image for $stage"}
}
# Crossed labels must also fail against the actual captures.
foreach($case in @(@{row=$rows[0];goal=$empty},@{row=$rows[1];goal=$full})){
    $rejected=$false
    try {Confirm-Load $case.row $case.row.load $case.goal}
    catch {
        if($_.Exception.Message -notmatch ' expected [0-9]+, received [0-9]+'){throw}
        $rejected=$true
    }
    if(!$rejected){throw 'Opposite rack load was accepted'}
}
$rows | Format-Table
