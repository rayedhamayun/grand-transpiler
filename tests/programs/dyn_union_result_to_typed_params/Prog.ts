function parse(flag: number): any {
    return flag > 0 ? flag * 100 : "invalid";
}

function cents(n: number): string {
    return "$" + Math.trunc(n / 100) + "." + (n % 100 < 10 ? "0" : "") + (n % 100);
}

function shout(s: string): string {
    return s + "!";
}

function show(flag: number): string {
    const r = parse(flag);
    if (typeof r === "number") {
        return cents(r + 5);
    }
    return shout(r);
}

export function run(): void {
    console.log(show(3));
    console.log(show(0));
    console.log(show(12));
}
