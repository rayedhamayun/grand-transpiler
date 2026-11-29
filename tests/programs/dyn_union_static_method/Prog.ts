class Counter {
    count: number = 0;

    tick(): number {
        this.count = this.count + 1;
        return this.count;
    }
}

class Describer {
    static of(v: any): string {
        if (v instanceof Counter) {
            return "counter at " + v.count;
        }
        return "value " + v;
    }
}

export function run(): void {
    const c = new Counter();
    c.tick();
    console.log(Describer.of(c));
    console.log(Describer.of("x"));
    console.log(Describer.of(5));
}
