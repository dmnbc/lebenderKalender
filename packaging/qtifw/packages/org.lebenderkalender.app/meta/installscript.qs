function Component()
{
    constructor();
}

Component.prototype.createOperations = function()
{
    component.createOperations();
    if (systemInfo.productType === "windows") {
        component.addOperation(
            "CreateShortcut",
            "@TargetDir@/bin/lebender-kalender.exe",
            "@StartMenuDir@/Lebender Kalender.lnk",
            "workingDirectory=@TargetDir@/bin",
            "iconPath=@TargetDir@/bin/lebender-kalender.exe",
            "iconId=0",
            "description=Lebender Kalender starten"
        );
    }
};
