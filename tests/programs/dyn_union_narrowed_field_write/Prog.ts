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

function reset(v: any): string {
    if (v instanceof Point) {
        v.x = 10;
        return "point now " + v.sum();
    }
    return "left " + v;
}

export function run(): void {
    console.log(reset(new Point(1, 2)));
    console.log(reset("text"));
}
