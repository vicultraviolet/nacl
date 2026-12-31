export module nacl:encoding;

import :types;
import :option;
import :slice;
import :list;
import :string_slice;
import :string;

export namespace nacl {
    enum class TextEncoding : u8 {
        Binary = 1, // {:b}
        Octal,      // {:o}
        Decimal,    // {:d}
        Hex,        // {:x}
        Base64,     // {:=}
        Utf8        // {:t}
    };

    [[nodiscard]] String EncodeBinary(
        Slice<const ubyte> bytes,
        Option<char> padding = Some(' ')
    ) {
        auto out = String::Reserve(bytes.length() * (8 + padding.is_some()));

        for (usize i = 0; i < bytes.length(); i++) {
            if (padding.is_some() && i != 0)
                out.push(*padding.ptr());

            for (usize j = 0; j < 8; j++) {
                if (bytes[i] & (1 << (7 - j)))
                    out.push('1');
                else
                    out.push('0');
            }
        }

        return out;
    }
    [[nodiscard]] String EncodeOctal(
        Slice<const ubyte> bytes,
        Option<char> padding = Some(' ')
    ) {
        auto out = String::Reserve(bytes.length() * (3 + padding.is_some()));

        for (usize i = 0; i < bytes.length(); i++) {
            if (padding.is_some() && i != 0)
                out.push(*padding.ptr());

            out.push((char)('0' + ((bytes[i] >> 6) & 0x07)));
            out.push((char)('0' + ((bytes[i] >> 3) & 0x07)));
            out.push((char)('0' + (bytes[i] & 0x07)));
        }

        return out;
    }
    [[nodiscard]] String EncodeDecimal(
        Slice<const ubyte> bytes,
        Option<char> padding = Some(' ')
    ) {
        auto out = String::Reserve(bytes.length() * (3 + padding.is_some()));

        for (usize i = 0; i < bytes.length(); i++) {
            if (padding.is_some() && i != 0)
                out.push(*padding.ptr());

            out.push((char)('0' + (bytes[i] / 100)));
            out.push((char)('0' + ((bytes[i] / 10) % 10)));
            out.push((char)('0' + (bytes[i] % 10)));
        }

        return out;
    }
    [[nodiscard]] String EncodeHex(
        Slice<const ubyte> bytes,
        Option<char> padding = Some(' ')
    ) {
        static const char k_Table[] = "0123456789abcdef";

        auto out = String::Reserve(bytes.length() * (2 + padding.is_some()));

        for (usize i = 0; i < bytes.length(); i++) {
            if (padding.is_some() && i != 0)
                out.push(*padding.ptr());

            out.push(k_Table[(bytes[i] >> 4) & 0x0F]);
            out.push(k_Table[bytes[i] & 0x0F]);
        }

        return out;
    }
    [[nodiscard]] String EncodeBase64(Slice<const ubyte> bytes) {
        static const char k_Table[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

        auto out = String::Reserve(4 * ((bytes.length() + 2) / 3));

        for (usize i = 0; i < bytes.length(); i += 3) {
            u32 octet_a = bytes[i];
            u32 octet_b = (i + 1 < bytes.length()) ? bytes[i + 1] : 0;
            u32 octet_c = (i + 2 < bytes.length()) ? bytes[i + 2] : 0;

            u32 triple = (octet_a << 16) | (octet_b << 8) | octet_c;

            out.push(k_Table[(triple >> 18) & 0x3F]);
            out.push(k_Table[(triple >> 12) & 0x3F]);

            if (i + 1 < bytes.length())
                out.push(k_Table[(triple >> 6) & 0x3F]);
            else
                out.push('=');

            if (i + 2 < bytes.length())
                out.push(k_Table[triple & 0x3F]);
            else
                out.push('=');
        }

        return out;
    }
    [[nodiscard]] String EncodeUtf8(Slice<const ubyte> bytes) {
        return String::New(bytes);
    }

    [[nodiscard]] String Encode(
        Slice<const ubyte> bytes,
        TextEncoding encoding,
        Option<char> padding = Some(' ')
    ) {
        switch (encoding) {
            case TextEncoding::Binary:  return EncodeBinary(bytes, padding);
            case TextEncoding::Octal:   return EncodeOctal(bytes, padding);
            case TextEncoding::Decimal: return EncodeDecimal(bytes, padding);
            case TextEncoding::Hex:     return EncodeHex(bytes, padding);
            case TextEncoding::Base64:  return EncodeBase64(bytes);
            case TextEncoding::Utf8:    return EncodeUtf8(bytes);
        }
    }

    [[nodiscard]] List<ubyte> DecodeBinary(StringSlice str, bool padding) {
        auto chars = str.chars();

        usize chunk_size = 8 + padding;
        usize byte_count = (chars.length() + padding) / chunk_size;

        auto bytes = List<ubyte>::Reserve(byte_count);

        for (usize i = 0; i < byte_count; i++) {
            usize offset = i * chunk_size;

            ubyte byte = 0;
            for (usize j = 0; j < 8; j++) {
                if (chars[offset + j] == '1')
                    byte |= (1 << (7 - j));
            }

            bytes.add_to_back(byte);
        }

        return bytes;
    }
    [[nodiscard]] List<ubyte> DecodeOctal(StringSlice str, bool padding) {
        auto chars = str.chars();

        usize chunk_size = 3 + padding;
        usize byte_count = (chars.length() + padding) / chunk_size;

        auto bytes = List<ubyte>::Reserve(byte_count);

        for (usize i = 0; i < byte_count; i++) {
            usize offset = i * chunk_size;

            ubyte byte = 0;
            byte |= (ubyte)(chars[offset] - '0') << 6;
            byte |= (ubyte)(chars[offset + 1] - '0') << 3;
            byte |= (ubyte)(chars[offset + 2] - '0');

            bytes.add_to_back(byte);
        }

        return bytes;
    }
    [[nodiscard]] List<ubyte> DecodeDecimal(StringSlice str, bool padding) {
        auto chars = str.chars();

        usize chunk_size = 3 + padding;
        usize byte_count = (chars.length() + padding) / chunk_size;

        auto bytes = List<ubyte>::Reserve(byte_count);

        for (usize i = 0; i < byte_count; i++) {
            usize offset = i * chunk_size;

            ubyte byte = 0;
            byte += (ubyte)(chars[offset] - '0') * 100;
            byte += (ubyte)(chars[offset + 1] - '0') * 10;
            byte += (ubyte)(chars[offset + 2] - '0');

            bytes.add_to_back(byte);
        }

        return bytes;
    }
    [[nodiscard]] constexpr ubyte HexCharToValue(char c) {
        if (c >= '0' && c <= '9')
            return c - '0';
        if (c >= 'a' && c <= 'f')
            return c - 'a' + 10;
        if (c >= 'A' && c <= 'F')
            return c - 'A' + 10;

        return 0;
    }
    [[nodiscard]] List<ubyte> DecodeHex(StringSlice str, bool padding) {
        auto chars = str.chars();

        usize chunk_size = 2 + padding;
        usize byte_count = (chars.length() + padding) / chunk_size;

        auto bytes = List<ubyte>::Reserve(byte_count);

        for (usize i = 0; i < byte_count; i++) {
            usize offset = i * chunk_size;

            ubyte high = HexCharToValue(chars[offset]);
            ubyte low = HexCharToValue(chars[offset + 1]);

            bytes.add_to_back((ubyte)((high << 4) | low));
        }

        return bytes;
    }

    [[nodiscard]] constexpr u32 Base64CharToValue(char c) {
        if (c >= 'A' && c <= 'Z')
            return c - 'A';
        if (c >= 'a' && c <= 'z')
            return c - 'a' + 26;
        if (c >= '0' && c <= '9')
            return c - '0' + 52;
        if (c == '+')
            return 62;
        if (c == '/')
            return 63;

        return 0;
    }
    [[nodiscard]] List<ubyte> DecodeBase64(StringSlice str) {
        auto chars = str.chars();

        usize padding_count = 0;
        if (chars.length() > 0 && chars[chars.length() - 1] == '=')
            padding_count++;
        if (chars.length() > 1 && chars[chars.length() - 2] == '=')
            padding_count++;

        usize max_bytes = chars.length() / 4 * 3;
        usize byte_count = max_bytes > padding_count ? max_bytes - padding_count : 0;

        auto bytes = List<ubyte>::Reserve(byte_count);

        for (usize i = 0; i < chars.length(); i += 4) {
            u32 triple = 0;
            for (usize j = 0; j < 4; j++) {
                if (i + j < chars.length())
                    triple |= Base64CharToValue(chars[i + j]) << (18 - j * 6);
            }

            for (usize j = 0; j < 3; j++) {
                if (bytes.length() < byte_count)
                    bytes.add_to_back((ubyte)((triple >> (16 - j * 8)) & 0xFF));
            }
        }

        return bytes;
    }
    [[nodiscard]] List<ubyte> DecodeUtf8(StringSlice str) {
        auto bytes = List<ubyte>::Reserve(str.size());
        for (usize i = 0; i < str.size(); i++)
            bytes.add_to_back((ubyte)str.ptr()[i]);
        return bytes;
    }

    [[nodiscard]] List<ubyte> Decode(
        StringSlice str,
        TextEncoding encoding,
        bool padding
    ) {
        switch (encoding) {
            case TextEncoding::Binary:  return DecodeBinary(str, padding);
            case TextEncoding::Octal:   return DecodeOctal(str, padding);
            case TextEncoding::Decimal: return DecodeDecimal(str, padding);
            case TextEncoding::Hex:     return DecodeHex(str, padding);
            case TextEncoding::Base64:  return DecodeBase64(str);
            case TextEncoding::Utf8:    return DecodeUtf8(str);
        }
    }

    [[nodiscard]] constexpr char TextEncoding_GetFormat(TextEncoding encoding) {
        switch (encoding) {
            case TextEncoding::Binary:  return 'b';
            case TextEncoding::Octal:   return 'o';
            case TextEncoding::Decimal: return 'd';
            case TextEncoding::Hex:     return 'x';
            case TextEncoding::Base64:  return '=';
            case TextEncoding::Utf8:    return 't';
        }
    }
    [[nodiscard]] Option<TextEncoding> TextEncoding_FromFormat(char c) {
        switch (c) {
            case 'b': return Some(TextEncoding::Binary);
            case 'o': return Some(TextEncoding::Octal);
            case 'd': return Some(TextEncoding::Decimal);
            case 'x': return Some(TextEncoding::Hex);
            case '=': return Some(TextEncoding::Base64);
            case 't': return Some(TextEncoding::Utf8);
            default:  return None();
        }
    }

    [[nodiscard]] StringSlice TextEncoding_GetPrefix(TextEncoding encoding) {
        switch (encoding) {
            case TextEncoding::Binary:  return "0b"sv;
            case TextEncoding::Octal:   return "0o"sv;
            case TextEncoding::Decimal: return "0d"sv;
            case TextEncoding::Hex:     return "0x"sv;
            case TextEncoding::Base64:  return ""sv;
            case TextEncoding::Utf8:    return ""sv;
        }
    }
} // export namespace nacl
