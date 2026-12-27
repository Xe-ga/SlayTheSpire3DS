# Small, offline checks of the same .NET launcher that is shipped to players.
# They never launch Java or modify a Steam folder.
$ErrorActionPreference='Stop'
$base=(Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..')).Path
$exe=Join-Path $base 'StS3D-Builder-1.0.4.exe'
$assembly=[Reflection.Assembly]::LoadFrom($exe)
$flags=[Reflection.BindingFlags]'NonPublic, Static'
$steam=$assembly.GetType('StS3D.Steam')
$builder=$assembly.GetType('StS3D.Builder')
$root=Join-Path $base ('build\forge\smoke-'+[guid]::NewGuid().ToString('N'))
$oldTemp=$env:TEMP
try {
    $null=New-Item -ItemType Directory -Path $root
    $env:TEMP=$root
    $source=Join-Path $root 'Игра Steam'
    $null=New-Item -ItemType Directory -Path $source
    $target=Join-Path $root 'StS3D.cia'
    [IO.File]::WriteAllText($target,'keep')
    $unique=$steam.GetMethod('Unique',$flags).Invoke($null,@($target.ToString()))
    if ($unique -ne (Join-Path $root 'StS3D (2).cia')) {throw 'duplicate output name'}
    $hbl=Join-Path $root 'StS3D.3dsx'
    [IO.File]::WriteAllText($hbl,'keep')
    if($steam.GetMethod('Unique',$flags).Invoke($null,@($hbl.ToString())) -ne (Join-Path $root 'StS3D (2).3dsx')){throw 'Wrong extension on duplicate 3DSX'}
    Remove-Item -LiteralPath $hbl
    $ctor=$builder.GetConstructors([Reflection.BindingFlags]'NonPublic,Instance')[0]
    $method=$builder.GetMethod('Run',[Reflection.BindingFlags]'NonPublic, Instance')
    foreach($case in 'missing','version','destination','cancel') {
        if($case -eq 'version'){
            $null=New-Item -ItemType Directory -Path (Join-Path $source 'jre\bin')
            [IO.File]::WriteAllText((Join-Path $source 'jre\bin\java.exe'),'fixture')
            [IO.File]::WriteAllText((Join-Path $source 'desktop-1.0.jar'),'fixture')
        }
        $token=[Threading.CancellationToken]::new($case -eq 'cancel')
        $instance=$ctor.Invoke(@([Action[int,string]]{param($i,$s)},$token))
        $out=if($case -eq 'destination'){Join-Path $source 'wrong.cia'}else{$target}
        $result='unexpected success'
        try { $method.Invoke($instance,@($source.ToString(),$out.ToString())) }
        catch {
            $fault=$_.Exception.GetBaseException()
            $result=if($fault -is [OperationCanceledException]){'cancel'}else{$fault.Message}
        }
        if($case -ne $result){throw "Expected $case, got $result"}
        if([IO.File]::ReadAllText($target) -ne 'keep'){throw 'Output overwritten'}
        if((Get-ChildItem -Force -LiteralPath $root).Count -ne 2){throw 'Temporary files leaked'}
        Write-Output "$case OK"
    }
} finally {
    $env:TEMP=$oldTemp
    $location=(Resolve-Path -LiteralPath $root).Path
    if((Split-Path -Parent $location) -eq (Join-Path $base 'build\forge') -and
        (Split-Path -Leaf $location) -match '^smoke-[0-9a-f]{32}$' -and
        !(Get-ChildItem -LiteralPath $location -Recurse -Force -Attributes ReparsePoint)){
        Remove-Item -LiteralPath $location -Recurse -Force
    }
}

