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

function advance(counter: any, times: any): any {
    let last: any = 0;
    for (let i: any = 0; i < times; i++) {
        last = counter.tick();
    }
    return last;
}

export function run(): void {
    console.log(advance(new Counter(4), 3));
    const shared = new Counter(10);
    advance(shared, 2);
    console.log(shared.count);
}
