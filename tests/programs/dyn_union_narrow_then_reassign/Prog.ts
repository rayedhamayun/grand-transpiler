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
    let v: any = new Point(1, 2);
    if (v instanceof Point) {
        console.log(v.sum());
        v = 10;
        console.log(v + 1);
        v = "after";
        console.log(v + "!");
    }
    v = new Point(5, 5);
    if (v instanceof Point) {
        const s = v.sum();
        v = s * 2;
    }
    console.log(typeof v === "number" ? "doubled " + v : "unchanged");
}
