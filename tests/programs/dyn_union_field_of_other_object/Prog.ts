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

class Box {
    item: any = 0;
}

function inspect(box: Box): string {
    const item: any = box.item;
    if (item instanceof Point) {
        return "box holds point " + item.sum();
    }
    return "box holds " + item;
}

export function run(): void {
    const box = new Box();
    console.log(inspect(box));
    box.item = new Point(4, 4);
    console.log(inspect(box));
}
