class Counter {
    count: number = 0;

    tick(): number {
        this.count = this.count + 1;
        return this.count;
    }
}

class Station {
    attached: Counter = new Counter();

    attach(c: Counter): number {
        this.attached = c;
        return c.tick();
    }
}

export function run(): void {
    const station: any = new Station();
    const counter: any = new Counter();
    counter.tick();
    console.log(station.attach(counter));
    console.log(station.attached.count);
}
