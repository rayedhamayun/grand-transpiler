class Point {
    x: any;
    y: any;

    constructor(x: any, y: any) {
        this.x = x;
        this.y = y;
    }

    sum(): any {
        return this.x + this.y;
    }
}

export function run(): void {
    const p = new Point(3, 4);
    console.log(p.sum());
    p.x = p.x * 10;
    console.log(p.sum());
}
