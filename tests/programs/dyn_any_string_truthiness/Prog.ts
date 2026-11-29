function present(s: any): string {
    return s ? "yes " + s : "no";
}

function firstNonEmpty(a: any, b: any): any {
    if (a) {
        return a;
    }
    return b;
}

export function run(): void {
    console.log(present(""));
    console.log(present("a"));
    console.log(firstNonEmpty("", "fallback"));
    console.log(firstNonEmpty("first", "fallback"));
    let s: any = "";
    while (!s) {
        s = s + "filled";
    }
    console.log(s);
}
