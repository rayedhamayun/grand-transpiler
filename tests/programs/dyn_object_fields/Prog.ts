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
    const c: any = new Counter(2);
    c.count = 100;
    c.step = c.step * 5;
    c.tick();
    console.log(c.count + " " + c.step);
}
