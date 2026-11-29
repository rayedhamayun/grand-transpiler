class Counter {
    count: number = 0;
    step: number;

    constructor(step: number) {
        this.step = step;
    }

    tick(): number {
        this.count += this.step;
        return this.count;
    }
}

class Holder {
    item: any;

    constructor(item: any) {
        this.item = item;
    }

    use(): number {
        return this.item.tick();
    }
}

export function run(): void {
    const h = new Holder(new Counter(6));
    h.use();
    console.log(h.use());
    console.log(h.item.count);
}
