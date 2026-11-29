class Meter {
    private reading: any;

    constructor(start: any) {
        this.reading = start;
    }

    value(): any {
        return this.reading;
    }

    advance(by: any): Meter {
        this.reading = this.reading + by;
        return this;
    }
}

export function run(): void {
    const m = new Meter(100);
    console.log(m.value() + 1);
    m.advance(5).advance(-2);
    console.log(m.value() * 2);
    const n = new Meter(m.value() - 100);
    console.log(n.advance(m.value()).value());
}
