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

export function run(): void {
    const c: any = new Counter(3);
    c.tick();
    c.tick();
    console.log(c.tick());
}
