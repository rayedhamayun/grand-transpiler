function repeat(s: string, n: number): string {
    let out = "";
    for (let i = 0; i < n; i++) {
        out = out + s;
    }
    return out;
}

function padLeft(s: string, width: number, fill: string): string {
    let out = s;
    while (out.length < width) {
        out = fill + out;
    }
    return out;
}

function box(text: string): string {
    const edge = "+" + repeat("-", text.length + 2) + "+";
    return edge + "|" + " " + text + " " + "|" + edge;
}

export function run(): void {
    console.log(repeat("ab", 3) + "|" + repeat("x", 0) + "|");
    console.log(padLeft("42", 6, "0") + " " + padLeft("toolong", 3, "*"));
    console.log(box("hi"));
    const a = repeat("na", 4) + " batman";
    const b = "nananana" + " " + "batman";
    console.log(a === b ? "same text" : "different text");
    console.log(a.length + b.length + " " + (a.length > 10 ? "long" : "short"));
    let table = "";
    for (let i = 1; i <= 3; i++) {
        table = table + padLeft("" + i * i * i, 4, " ") + ";";
    }
    console.log(table);
}
