class Calc {
    total: number = 0;

    add(amount: number): Calc {
        this.total = this.total + amount;
        return this;
    }
}

export function run(): void {
    const calc: any = new Calc();
    const step: any = 5;
    const big: any = step * 10;
    calc.add(step).add(big);
    console.log(calc.total);
}
