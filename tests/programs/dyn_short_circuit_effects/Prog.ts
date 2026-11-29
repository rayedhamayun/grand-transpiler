let calls = 0;

function check(result: boolean): boolean {
    calls = calls + 1;
    return result;
}

export function run(): void {
    const yes: any = true;
    const no: any = false;
    if (no && check(true)) {
        console.log("never");
    }
    if (yes || check(true)) {
        console.log("short");
    }
    if (yes && check(true)) {
        console.log("both");
    }
    console.log("calls " + calls);
}
