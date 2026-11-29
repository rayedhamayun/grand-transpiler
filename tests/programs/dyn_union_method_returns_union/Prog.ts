class Point {
    x: number;
    y: number;

    constructor(x: number, y: number) {
        this.x = x;
        this.y = y;
    }

    sum(): number {
        return this.x + this.y;
    }
}

class Parser {
    parse(text: string): any {
        if (text == "origin") {
            return new Point(0, 0);
        }
        if (text == "seven") {
            return 7;
        }
        return text;
    }
}

export function run(): void {
    const p = new Parser();
    const a: any = p.parse("origin");
    const b: any = p.parse("seven");
    const c: any = p.parse("other");
    console.log(a instanceof Point ? "point " + a.sum() : "not a point");
    console.log(typeof b === "number" ? "number " + (b * 3) : "not a number");
    console.log(typeof c === "string" ? "text " + c : "not text");
}
