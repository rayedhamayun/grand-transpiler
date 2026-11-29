function size(v: any): number {
    return v.length;
}

function longer(a: any, b: any): any {
    return a.length >= b.length ? a : b;
}

export function run(): void {
    const word: any = "transpiler";
    console.log(size(word));
    console.log(size("") + size("ab"));
    console.log(longer("short", "longest"));
    console.log(size(longer(word, "x")) * 2);
}
