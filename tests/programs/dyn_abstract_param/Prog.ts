abstract class Handler {
    abstract handle(input: any): any;

    twice(input: any): any {
        return this.handle(this.handle(input));
    }
}

class Adder extends Handler {
    override handle(input: any): any {
        return input + 3;
    }
}

export function run(): void {
    const h: Handler = new Adder();
    console.log(h.handle(1));
    console.log(h.twice(10));
}
