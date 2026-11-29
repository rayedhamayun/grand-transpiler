class Counter {
    count: any = 0;
    step: any;

    constructor(step: any) {
        this.step = step;
    }

    tick(): any {
        this.count = this.count + this.step;
        return this.count;
    }
}

export function run(): void {
    const c = new Counter(3);
    c.tick();
    c.tick();
    console.log(c.tick());
    c.step = -1;
    console.log(c.tick() + c.tick());
    c.step = c.count;
    console.log(c.tick());
}
