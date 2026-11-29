class Vehicle {
    protected wheels: number;
    protected name: string;

    constructor(name: string, wheels: number) {
        this.name = name;
        this.wheels = wheels;
    }

    describe(): string {
        return this.name + " on " + this.wheels + " wheels";
    }

    cost(): number {
        return this.wheels * 100;
    }
}

class Car extends Vehicle {
    protected doors: number;

    constructor(name: string, doors: number) {
        super(name, 4);
        this.doors = doors;
    }

    describe(): string {
        return super.describe() + ", " + this.doors + " doors";
    }

    cost(): number {
        return super.cost() + this.doors * 50;
    }
}

class SportsCar extends Car {
    private turbo: boolean;

    constructor(name: string, turbo: boolean) {
        super(name, 2);
        this.turbo = turbo;
    }

    describe(): string {
        return super.describe() + (this.turbo ? ", turbo" : "");
    }

    cost(): number {
        return super.cost() * 2 + (this.turbo ? 1000 : 0);
    }
}

function quote(v: Vehicle): string {
    return v.describe() + ": " + v.cost();
}

export function run(): void {
    console.log(quote(new Vehicle("cart", 2)));
    console.log(quote(new Car("sedan", 4)));
    console.log(quote(new SportsCar("roadster", true)));
    console.log(quote(new SportsCar("coupe", false)));
}
