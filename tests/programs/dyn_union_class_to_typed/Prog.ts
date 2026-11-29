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

function shift(p: Point, by: number): Point {
    return new Point(p.x + by, p.y + by);
}

export function run(): void {
    let v: any = 3;
    v = new Point(1, 2);
    if (v instanceof Point) {
        const typed: Point = v;
        console.log(shift(typed, 10).sum());
        console.log(shift(v, 1).x);
    }
}
