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

function check(v: any): string {
    return v ? "truthy" : "falsy";
}

export function run(): void {
    console.log(check(new Point(0, 0)));
    console.log(check(0));
    console.log(check(3));
    console.log(check(""));
    console.log(check("a"));
}
