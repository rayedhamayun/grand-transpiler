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

function area(p: Point): number {
    return p.x * p.y;
}

export function run(): void {
    const v: any = new Point(6, 7);
    console.log(area(v));
    const typed: Point = v;
    console.log(typed.sum());
}
