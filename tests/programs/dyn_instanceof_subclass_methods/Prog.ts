class Animal {
    name: string;

    constructor(name: string) {
        this.name = name;
    }

    sound(): string {
        return "...";
    }

    describe(): string {
        return this.name + " says " + this.sound();
    }
}

class Dog extends Animal {
    constructor() {
        super("dog");
    }

    override sound(): string {
        return "woof";
    }

    fetch(): string {
        return "fetched";
    }
}

class Cat extends Animal {
    constructor() {
        super("cat");
    }

    override sound(): string {
        return "meow";
    }

    purr(): string {
        return "purr";
    }
}

function interact(pet: any): string {
    if (pet instanceof Dog) {
        return pet.fetch();
    }
    if (pet instanceof Cat) {
        return pet.purr();
    }
    return pet.describe();
}

export function run(): void {
    console.log(interact(new Dog()));
    console.log(interact(new Cat()));
    console.log(interact(new Animal("owl")));
}
