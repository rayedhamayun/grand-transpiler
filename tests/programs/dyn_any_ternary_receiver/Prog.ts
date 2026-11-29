class Robot {
    id: number;

    constructor(id: number) {
        this.id = id;
    }

    name(): string {
        return "robot-" + this.id;
    }
}

class Person {
    first: string;

    constructor(first: string) {
        this.first = first;
    }

    name(): string {
        return this.first;
    }
}

function greet(useRobot: boolean, n: number): string {
    const who: any = useRobot ? new Robot(n) : new Person("ann");
    return "hello " + who.name();
}

export function run(): void {
    console.log(greet(true, 7));
    console.log(greet(false, 7));
    for (let i = 0; i < 3; i++) {
        console.log(greet(i % 2 === 0, i));
    }
}
