#include "../opennurbs_public_examples.h"

static void Usage(const char* exe_name)
{
  if (nullptr == exe_name)
    exe_name = "example_convert";

  printf("%s version %d (%u)\n", exe_name, ON_BinaryArchive::CurrentArchiveVersion(), ON::Version());
  printf("Copyright (c) 1993-2026, Robert McNeel & Associates\n\n");

  printf(
    "Usage: %s input.3dm output.3dm [--version=0] [--log=logfile_path]\n"
    "  version is a Rhino version (2-%d) or a 3dm version (20, 30, ..., %d).\n"
    "  Default version is %d.\n"
    "  logfile_path is the path to the text log representing the file that was read.\n"
    "\n",
    exe_name,
    ON_BinaryArchive::CurrentArchiveVersion() / 10,
    ON_BinaryArchive::CurrentArchiveVersion(),
    ON_BinaryArchive::CurrentArchiveVersion()
  );

  printf(
    "%s reads a 3dm file and writes a new 3dm file using the specified file version.\n"
    "If the optional --version argument is not specified, a version %d file is written.\n"
    "If an error or warning occurs during conversion, this program ends with exit code 1.\n"
    "Successful conversion ends with exit code 0.\n\n",
    exe_name, 
    ON_BinaryArchive::CurrentArchiveVersion()
  );
}

// Returns the 3dm archive version to write, or -1 if requested_version is not valid.
// Accepts 0 (current), a Rhino version 2-9, or an archive version 20, 30, ..., 90.
// ONX_Model::Write() writes the current version when it's given an invalid one.
static int ArchiveVersionToWrite(int requested_version)
{
  if (0 == requested_version)
    return 0;
  const int current_version = ON_BinaryArchive::CurrentArchiveVersion();
  const int rhino_version = (requested_version >= 10 && 0 == requested_version % 10)
    ? requested_version / 10
    : requested_version;
  if (rhino_version < 2 || rhino_version > current_version / 10)
    return -1;
  return (rhino_version < 5) ? rhino_version : 10 * rhino_version;
}

static bool HasErrorsOrWarnings(ON_TextLog* log, const ON_ErrorLog& error_log, const char* operation)
{
  ON_String msg;
  if (ON_GetErrorCount() > 0)
  {
    msg.Format("%d errors: %s\n", ON_GetErrorCount(), operation);
    log->Print(msg);
    error_log.Dump(*log);
    return true;
  }
  if (ON_GetWarningCount() > 0)
  {
    msg.Format("%d warnings: %s\n", ON_GetWarningCount(), operation);
    log->Print(msg);
    error_log.Dump(*log);
    return true;
  }
  return false;
}

int main(int argc, const char *argv[])
{
  // If you are using OpenNURBS as a Windows DLL, then you MUST use
  // ON::OpenFile() to open the file.  If you are not using OpenNURBS
  // as a Windows DLL, then you may use either ON::OpenFile() or fopen()
  // to open the file.

  if (argc < 2)
  {
    Usage(argv[0]);
    return 0;
  }

  // Call once in your application to initialze opennurbs library
  ON::Begin();

  // Saves the first ON_ErrorLog::MaximumEventCount errors and warnings so
  // HasErrorsOrWarnings() can print them. Release builds don't print them otherwise.
  ON_ErrorLog error_log;
  error_log.EnableLogging();

  int version = 0; // write current Rhino file

                   // default dump is to stdout
  ON_TextLog dump_to_stdout;
  ON_TextLog* dump = &dump_to_stdout;

  ON_String input;
  ON_String output;
  ON_String logfile;

  for (int argi = 1; argi < argc; argi++)
  {
    ON_String arg(argv[argi]);

    if (arg.Left(10).CompareOrdinal("--version=", true) == 0)
    {
      arg = arg.Mid(10);
      version = atoi(arg);
      continue;
    }

    if (arg.CompareOrdinal("/v", true) == 0 || arg.CompareOrdinal("-v", true) == 0)
    {
      if (argi + 1 >= argc)
      {
        // -v with no version number after it
        input = ON_String::EmptyString;
        break;
      }
      argi++;
      const char* sversion = argv[argi];
      version = atoi(sversion);
      continue;
    }

    if (arg.Left(6).CompareOrdinal("--log=", true) == 0)
    {
      arg = arg.Mid(6);
      logfile = arg;
      continue;
    }

    if (input.IsEmpty())
    {
      input = arg;
      if (false == ON_FileStream::Is3dmFile(input, true))
      {
        input = ON_String::EmptyString;
        break;
      }
      continue;
    }

    if (output.IsEmpty())
    {
      output = arg;
      continue;
    }

    // Invalid command line parameter
    input = ON_String::EmptyString;
    output = ON_String::EmptyString;
    break;
  }

  if (input.IsEmpty() || output.IsEmpty())
  {
    Usage(argv[0]);
    return 1;
  }

  const int archive_version = ArchiveVersionToWrite(version);
  if (archive_version < 0)
  {
    dump->Print(
      "Invalid version %d. Use a Rhino version 2-%d or a 3dm version 20, 30, ..., %d.\n",
      version,
      ON_BinaryArchive::CurrentArchiveVersion() / 10,
      ON_BinaryArchive::CurrentArchiveVersion()
    );
    return 1;
  }


  dump->Print("\nOpenNURBS Archive File:  %s\n", static_cast<const char*>(input) );

  // open file containing opennurbs archive
  FILE* archive_fp = ON_FileStream::Open3dmToRead(input);
  if (nullptr == archive_fp)
  {
    dump->Print("  Unable to open file.\n");
    return 1;
  }

  dump->PushIndent();

  // create achive object from file pointer
  ON_BinaryFile archive(ON::archive_mode::read3dm, archive_fp);

  // read the contents of the file into "model"
  ONX_Model model;
  bool rc = model.Read(archive, dump);
  // close the file
  ON::CloseFile(archive_fp);

  if (false == rc)
  {
    dump->Print("Errors during reading.\n");
    return 1;
  }

  if (HasErrorsOrWarnings(dump, error_log, "reading input file"))
    return 1;
  
  // print diagnostic
  dump->Print("Successfully read.\n");
  
  // Write file
  model.m_sStartSectionComments = "Converted by example_convert.exe";
  bool outrc = model.Write(output, archive_version, dump);
  if (HasErrorsOrWarnings(dump, error_log, "writing output file\n"))
    return 1;
  
  if (outrc)
  {
    dump->Print("model.Write(%s) succeeded.\n", static_cast<const char*>(output));
    ONX_Model model2;
    if (model2.Read(output, dump))
    {
      dump->Print("model2.Read(%s) succeeded.\n", static_cast<const char*>(output));
      if (HasErrorsOrWarnings(dump, error_log, "verifying output file"))
        return 1;

      if (!logfile.IsEmpty())
      {
        FILE* fp = ON::OpenFile(logfile, "w");
        ON_TextLog log(fp);
        model2.Dump(log);
        ON::CloseFile(fp);
      }

    }
    else
    {
      dump->Print("model2.Read(%s) failed.\n", static_cast<const char*>(output));
      return 1;
    }

    dump->PopIndent();
  }
  else
  {
    dump->Print("model.Write(%s) failed.\n", static_cast<const char*>(output));
    return 1;
  }

  // OPTIONAL: Call just before your application exits to clean
  //           up opennurbs class definition information.
  //           Opennurbs will not work correctly after ON::End()
  //           is called.
  ON::End();

  return 0;
}

