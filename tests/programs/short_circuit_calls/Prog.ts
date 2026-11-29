let calls = "";

function check(name: string, result: boolean): boolean {
    calls = calls + name;
    return result;
}

export function run(): void {
    if (check("a", false) && check("b", true)) {
        calls = calls + "!";
    }
    calls = calls + "|";
    if (check("c", true) || check("d", true)) {
        calls = calls + "!";
    }
    calls = calls + "|";
    const x = check("e", true) && (check("f", false) || check("g", true));
    calls = calls + (x ? "T" : "F") + "|";
    let n = 0;
    while (n < 5 && check("" + n, n % 2 === 0)) {
        n++;
    }
    console.log(calls);
    console.log(n);
}
