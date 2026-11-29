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
    const p = new Point(1, 1);
    let dx: any = 2;
    let dy: any = -1;
    p.x = p.x + dx;
    p.y = p.y + dy;
    console.log(p.x + "," + p.y);
    const q: any = new Point(dx * 3, dy * 3);
    console.log(q.sum() + p.sum());
    dx = q.x;
    console.log(dx - dy);
}
