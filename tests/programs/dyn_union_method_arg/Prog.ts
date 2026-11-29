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

class Board {
    total: number = 0;

    add(amount: number): void {
        this.total = this.total + amount;
    }
}

export function run(): void {
    const board = new Board();
    let v: any = 4;
    if (typeof v === "number") {
        board.add(v);
    }
    v = new Point(3, 3);
    if (v instanceof Point) {
        board.add(v.sum());
    }
    console.log(board.total);
}
