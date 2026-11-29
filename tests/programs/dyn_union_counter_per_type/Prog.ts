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
    value: any;
    next: Box | null;

    constructor(value: any, next: Box | null) {
        this.value = value;
        this.next = next;
    }
}

export function run(): void {
    let list: Box | null = new Box(3, new Box("ab", new Box(new Point(2, 2), new Box(5, new Box("c", null)))));
    let numbers = 0;
    let total = 0;
    let text = "";
    let points = 0;
    while (list !== null) {
        const v = list.value;
        if (typeof v === "number") {
            numbers++;
            total += v;
        } else if (typeof v === "string") {
            text = text + v;
        } else {
            points += v.sum();
        }
        list = list.next;
    }
    console.log(numbers + " " + total);
    console.log(text);
    console.log(points);
}
