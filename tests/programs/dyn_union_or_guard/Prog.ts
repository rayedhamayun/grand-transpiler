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

function small(v: any): string {
    return !(v instanceof Point) || v.sum() < 5 ? "small" : "large point";
}

export function run(): void {
    console.log(small(new Point(1, 1)));
    console.log(small(new Point(9, 9)));
    console.log(small("text"));
}
