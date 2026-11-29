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
    for (let i = 0; i < 3; i++) {
        const v = i == 1 ? new Point(i, 10) : i * 7;
        if (v instanceof Point) {
            console.log("point " + v.sum());
        } else {
            console.log("number " + v);
        }
    }
}
