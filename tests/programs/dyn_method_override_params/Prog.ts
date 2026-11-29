class Scaler {
    apply(value: any): any {
        return value * 2;
    }
}

class Tripler extends Scaler {
    override apply(value: any): any {
        return value * 3;
    }
}

function run2(s: Scaler, v: number): number {
    return s.apply(v);
}

export function run(): void {
    console.log(run2(new Scaler(), 5));
    console.log(run2(new Tripler(), 5));
}
