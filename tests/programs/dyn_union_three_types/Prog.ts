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

class Slot {
    held: any;

    constructor(held: any) {
        this.held = held;
    }

    weight(): number {
        const v = this.held;
        if (typeof v === "number") {
            return v * 10;
        }
        if (typeof v === "string") {
            return v.length;
        }
        return v.sum();
    }
}

function next(v: any): any {
    if (typeof v === "number") {
        return v > 2 ? "big" : v + 1;
    }
    if (typeof v === "string") {
        return new Point(v.length, 1);
    }
    return v.x;
}

export function run(): void {
    let v: any = 1;
    let trail = "";
    for (let i = 0; i < 6; i++) {
        const s = new Slot(v);
        trail = trail + s.weight() + " ";
        v = next(v);
    }
    console.log(trail);
}
