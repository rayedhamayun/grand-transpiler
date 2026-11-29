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
    let list: Box | null = new Box(1, new Box("skip", new Box(2, new Box(new Point(4, 4), new Box(100, null)))));
    let total = 0;
    let stoppedAt = 0;
    while (list !== null) {
        const v = list.value;
        list = list.next;
        if (typeof v === "string") {
            console.log("skipping " + v);
            continue;
        }
        if (v instanceof Point) {
            stoppedAt = v.sum();
            break;
        }
        total += v;
    }
    console.log(total + " " + stoppedAt);
    console.log(list === null ? "end" : "stopped early");
}
