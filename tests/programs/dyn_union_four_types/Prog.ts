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

function kind(v: any): string {
    if (typeof v === "boolean") {
        return v ? "yes" : "no";
    }
    if (typeof v === "number") {
        return "n" + (v + 1);
    }
    if (v instanceof Point) {
        return "p" + v.sum();
    }
    return "s" + v;
}

export function run(): void {
    console.log(kind(true));
    console.log(kind(false));
    console.log(kind(9));
    console.log(kind(new Point(4, 5)));
    console.log(kind("x"));
}
