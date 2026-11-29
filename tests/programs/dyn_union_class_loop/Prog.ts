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

export function run(): void {
    let v: any = 0;
    let total = 0;
    for (let i = 0; i < 6; i++) {
        if (i % 3 == 0) {
            v = i;
        } else if (i % 3 == 1) {
            v = "s" + i;
        } else {
            v = new Point(i, i);
        }
        if (typeof v === "number") {
            total = total + v;
        } else if (v instanceof Point) {
            total = total + v.sum();
        } else {
            console.log("skip " + v);
        }
    }
    console.log("total " + total);
}
