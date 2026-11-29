class Truck {
    label: string = "truck";
    wheels: number = 18;
}

class Bike {
    label: string = "bike";
    wheels: number = 2;
}

function describe(v: any): string {
    return v.label + " on " + v.wheels + " wheels";
}

export function run(): void {
    console.log(describe(new Truck()));
    console.log(describe(new Bike()));
}
