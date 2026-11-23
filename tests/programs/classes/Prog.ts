class Counter {
    count = 0;
    label: string;
    active = true;

    constructor(label: string) {
        this.label = label;
    }

    add(amount: number): void {
        this.count += amount;
        if (this.count > 10) {
            this.active = false;
        }
    }

    next(): number {
        this.count++;
        return this.count;
    }

    describe(): string {
        return this.label + "=" + this.count + (this.active ? "" : " (full)");
    }
}

class Pair {
    first: Counter;
    second: Counter;

    constructor(first: Counter, second: Counter) {
        this.first = first;
        this.second = second;
    }

    total(): number {
        return this.first.count + this.second.count;
    }

    larger(): Counter {
        return this.first.count >= this.second.count ? this.first : this.second;
    }
}

class Point {
    x = 0;
    y = 0;

    move(dx: number, dy: number): Point {
        const moved = new Point();
        moved.x = this.x + dx;
        moved.y = this.y + dy;
        return moved;
    }
}

const shared = new Counter("shared");

function fill(c: Counter, times: number): void {
    for (let i = 0; i < times; i++) {
        c.add(i);
    }
}

export function run(): void {
    const a = new Counter("a");
    const b = new Counter("b");
    a.add(3);
    b.next();
    b.next();
    fill(b, 5);
    console.log(a.describe());
    console.log(b.describe());
    const pair = new Pair(a, b);
    console.log(pair.total());
    console.log(pair.larger().label);
    const alias = a;
    alias.add(1);
    console.log(a.count);
    console.log(alias === a ? "same" : "different");
    console.log(a === b ? "same" : "different");
    shared.add(2);
    console.log(shared.describe());
    const p = new Point().move(2, 3).move(1, 1);
    console.log(p.x + "," + p.y);
}
