let setting: any = 10;

function effective(): string {
    if (typeof setting === "number") {
        return "level " + (setting + 1);
    }
    return "disabled";
}

export function run(): void {
    console.log(effective());
    setting = false;
    console.log(effective());
}
