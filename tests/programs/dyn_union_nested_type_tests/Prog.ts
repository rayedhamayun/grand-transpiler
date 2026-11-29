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
    if (typeof a === "number") {
        if (typeof b === "number") {
            return "nn " + (a + b);
        }
        if (b instanceof Point) {
            return "np " + (a * b.sum());
        }
        return "ns " + (a * 2) + b;
    } else {
        if (b instanceof Point) {
            return "sp " + a + b.sum();
        }
        return "ss " + a + b;
    }
}

export function run(): void {
    console.log(combine(1, 2));
    console.log(combine(3, "x"));
    console.log(combine("t", new Point(1, 6)));
    console.log(combine("t", "u"));
    console.log(combine(4, new Point(2, 3)));
    console.log(combine(4, "") === "ns 8" ? "match" : "differs");
}
