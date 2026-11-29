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

function combine(a: any, b: any): string {
    if (typeof a === "number" && typeof b === "number") {
        return "sum " + (a + b);
    }
    if (a instanceof Point && typeof b === "number") {
        return "shifted " + (a.sum() + b);
    }
    return "mixed";
}

export function run(): void {
    console.log(combine(2, 3));
    console.log(combine(new Point(1, 1), 10));
    console.log(combine("x", new Point(0, 0)));
}
