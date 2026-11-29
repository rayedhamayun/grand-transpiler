class Animal {
    name: string;

    constructor(name: string) {
        this.name = name;
    }
}

class Dog extends Animal {
    constructor() {
        super("rex");
    }

    fetch(): string {
        return "fetched";
    }
}

class Fish extends Animal {
    constructor() {
        super("nemo");
    }
}

function play(pet: any): string {
    if (pet instanceof Dog) {
        return pet.name + " " + pet.fetch();
    }
    return pet.name + " swims";
}

export function run(): void {
    console.log(play(new Dog()));
    console.log(play(new Fish()));
}
