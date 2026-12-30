function Find-UnrealLogError([string]$log,[string]$AdditionalPattern=''){
    # UE 5.9 prints these literal examples at frame zero without Error severity.
    # Exclude only the complete records. Never skip other lines in the same log.
    $example='^\[\d{4}\.\d\d\.\d\d-\d\d\.\d\d\.\d\d:\d{3}\]\[  0\]LogTemp: Error (?:(?:test|with context): UE::UnifiedErrorTest::Empty: \[Empty error\]|with param: UE::UnifiedErrorTest::WithInt: \[Error with int -7\])$'
    foreach($line in $log -split '\r?\n'){
        if($AdditionalPattern -and $line -match $AdditionalPattern){return $line}
        if($line -cmatch $example){continue}
        if($line -match 'Replay write failed|Fatal error|Ensure condition failed|LogTemp: Error|\b\w+:\s*(Error|Fatal):'){
            return $line
        }
    }
}
