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

function keep(v: any): any {
    return v;
}

function relay(v: any): any {
    return keep(keep(v));
}

export function run(): void {
    const a: any = relay(new Point(2, 2));
    const b: any = relay(12);
    console.log(a instanceof Point ? "point " + a.sum() : "other");
    console.log(typeof b === "number" ? "number " + (b + 1) : "other");
}
