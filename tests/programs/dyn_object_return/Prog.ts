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

function make(step: number): any {
    return new Counter(step);
}

export function run(): void {
    const c: any = make(7);
    c.tick();
    console.log(c.tick());
    console.log(make(1).tick());
}
