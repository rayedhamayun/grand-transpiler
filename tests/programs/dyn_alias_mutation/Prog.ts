class Counter {
    count: number = 0;

    tick(): number {
        this.count = this.count + 1;
        return this.count;
    }
}

export function run(): void {
    const first: any = new Counter();
    const second: any = first;
    first.tick();
    second.tick();
    console.log(first.count + " " + second.count);
    console.log(first === second ? "same object" : "different objects");
}
