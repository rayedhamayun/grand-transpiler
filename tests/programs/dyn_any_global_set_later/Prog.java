class Settings {
    int volume = 5;

    int louder() {
        volume = volume + 1;
        return volume;
    }
}

public class Prog {
    static Object current = null;

    static String volume() {
        return current == null ? "unset" : "volume " + ((Settings) current).volume;
    }

    static void init() {
        if (current == null) {
            current = new Settings();
        }
    }

    public static void run() {
        System.out.println(volume());
        init();
        System.out.println(volume());
        ((Settings) current).louder();
        init();
        System.out.println(((Settings) current).louder());
        System.out.println(volume());
    }
}
