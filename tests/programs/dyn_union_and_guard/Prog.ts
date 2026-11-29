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

function positive(v: any): string {
    return v instanceof Point && v.x > 0 ? "positive point" : "something else";
}

export function run(): void {
    console.log(positive(new Point(3, 0)));
    console.log(positive(new Point(-3, 0)));
    console.log(positive(5));
}
